#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <stack>
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <typeinfo>
#include <climits>
#include <cctype>

#define FREE_INDEX 5

using namespace std;

static bool isBlank(const string& s) {
    return s.find_first_not_of(" \t\r\n\v\f") == string::npos;
}

static bool parseNat(const string& s, int& out, int maxval = INT_MAX) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!isdigit((unsigned char)c)) return false;
    }
    int v;
    try {
        v = stoi(s);
    } catch (const exception&) {
        return false;           
    }
    if (v > maxval) return false;
    out = v;
    return true;
}

class CompileError : public std::runtime_error {
public:
    CompileError(const std::string& msg)
        : std::runtime_error(msg) {}
};

struct MinskyEmitter {
    string path;
    vector<string> buffer;
    int lin;
    MinskyEmitter(const string& path) {
        this->path = path;
        lin = 1;
    }
    void emitINC(int r, bool isp = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        buffer.push_back("i." + p + to_string(r) + ".\n");
    }
    void emitJZDEC(int r, int l, bool isp = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        buffer.push_back("j." + p + to_string(r) + "." + to_string(l) + "\n");
    }
    void emitCOPY(int a, int b, bool isp = false, bool ispr = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        string pr = "";
        if (ispr) pr = "*";
        buffer.push_back("c." + p + to_string(a) + "." + pr + to_string(b) + "\n");
    }

    void emitVAL(int r, int val, bool isp = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        buffer.push_back("v." + p + to_string(r) + "." + to_string(val) + "\n");
    }
    void emitSUBROUTINE(int r, string path, int argc = 0, bool isp = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        string reg = "";
        if (r!=4 || (r==4 && path!="/print")) reg = to_string(r);
        string argcstr = "";
        if (argc>0) {
            argcstr = ":" + to_string(argc);
        }
        buffer.push_back("s." + p + reg + "." + path + argcstr + "\n");
    }
    void emitHALT() {
        lin++;
        buffer.push_back("h..\n");
    }

    void emitACTION(int r, string path, int arglen) {
        lin++;
        buffer.push_back("x." + to_string(r) + "." + path + ":" + to_string(arglen) + "\n");
    }

    void emitNOT(int r, bool isp = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        buffer.push_back("not." + p + to_string(r) + ".\n");
    }

    void emitBINARY(int a, int b, const string& op, bool isp = false, bool ispr = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        string pr = "";
        if (ispr) pr = "*";
        string rop = "";
        if (op == "+") {
            rop = "add.";
        }
        else if (op == "-") {
            rop = "sub.";
        }
        else if (op == "*") {
            rop = "mul.";
        }
        else if (op == "==") {
            rop = "eql.";
        }
        else if (op == "/") {
            rop = "div.";
        }
        buffer.push_back(rop + p + to_string(a) + "." + pr + to_string(b) + "\n");
    }

    string getJZDEC(int r, int l, bool isp = false) {
        string p = "";
        if (isp) p = "*";
        return "j." + p + to_string(r) + "." + to_string(l) + "\n";
    }

    void emit_skip() {
        lin++;
        buffer.push_back("\n");
    }

    void emit_edit(const string& str, int line) {
        buffer[line-1] = str;
    }

    void emit_flush() {
        ofstream file(path);
        for (auto& str : buffer) {
            file << str;
        }
        file.close();
    }
};

class Fundecl;
class For;
class While;
class If;
class Assign;
class Return;
class Lit;
class Id;
class Call;
class Frame;
class Action;
class Break;
class Continue;
class PointTo;

class Visitor {
public:
    virtual void visit(For& ast, Frame& o) = 0;
    virtual void visit(While& ast, Frame& o) = 0;
    virtual void visit(If& ast, Frame& o) = 0;
    virtual void visit(Fundecl& ast, Frame& o) = 0;
    virtual void visit(Assign& ast, Frame& o) = 0;
    virtual void visit(Return& ast, Frame& o) = 0;
    virtual void visit(Call& ast, Frame& o) = 0;
    virtual void visit(Action& ast, Frame& o) = 0;
    virtual void visit(Break& ast, Frame& o) = 0;
    virtual void visit(Continue& ast, Frame& o) = 0;
    virtual void visit(PointTo& ast, Frame& o) = 0;
    virtual ~Visitor() = default;
};

class AST {
public:
    virtual void accept(Visitor&, Frame&) {};
    virtual ~AST() = default;
};

class Expr : public AST {
public:
    virtual ~Expr() = default;
};

class BinTerm : public Expr {
public:
    virtual ~BinTerm() = default;
};

class Term : public BinTerm {
public:
    virtual ~Term() = default;
};

class Id : public Term {
public:
    string name;

    Id(const string& name) {this->name = name;}
};

class Lit : public Term {
public:
    int value;

    Lit(int val) {this->value = val;}
};

class Call : public Expr {
public:
    string name;
    vector<Term*> args;

    Call(const string& name, const vector<Term*>& args) {
        this->name = name;
        this->args = args;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class UnOp : public Expr {
public:
    string name;
    string op;

    UnOp(const string& name, const string& op) {
        this->name = name;
        this->op = op;
    }
};

class Pointer : public Expr {
public:
    Term* ref;

    Pointer(Term* ref) {
        this->ref = ref;
    }
};

class BinOp : public BinTerm {
public:
    Term* left;
    BinTerm* right;
    string op;

    BinOp(Term* left, BinTerm* right, const string& op) {
        this->left = left;
        this->right = right;
        this->op = op;
    }
};

class Stmt : public AST {
public:
    int depth;
    bool marked = false;
    virtual ~Stmt() = default;
};

class AbStmt : public Stmt {
public:
    vector<Stmt*> body;
};

class Fundecl : public AbStmt {
public:
    string name;
    vector<string> params;
    int paramCount;

    Fundecl(const string& name, const vector<string>& params, int count) {
        this->depth = 0;
        this->name = name;
        this->params = params;
        this->paramCount = count;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Program {
public:
    string dirpath;
    vector<Fundecl> decls;
    vector<int> input;
    bool success;
    bool hasinput;
    Program(const string& dirpath) {
        this->dirpath = dirpath;
        success = false;
        hasinput = false;
    }
    Program(const string& dirpath, const vector<Stmt*>& decls, const vector<int>& input, bool hasinput) {
        bool flag = true;
        bool unflag = false;
        for (int i=0; i<(int)decls.size(); i++) {   
            if (typeid(*decls[i])==typeid(Fundecl)) {
                Fundecl* decl = static_cast<Fundecl*>(decls[i]);
                this->decls.push_back(*decl);
                if (decl->name == "main") flag = false;
            }
            else {
                unflag = true;
            }
        }
        if (flag || unflag) {
            success = false;
        }
        else {
            success = true;
        }
        this->dirpath = dirpath;
        this->input = input;
        this->hasinput = hasinput;
    }
};

class Assign : public Stmt {
public:
    string lhs;
    Expr* rhs;

    Assign(int depth, const string& lhs, Expr* rhs) {
        this->depth = depth;
        this->lhs = lhs;
        this->rhs = rhs;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class For : public AbStmt {
public:
    string counter;
    Term* init;

    For(int depth, const string& counter, Term* init) {
        this->depth = depth;
        this->counter = counter;
        this->init = init;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class While : public AbStmt {
public:
    Term* cond;

    While(int depth, Term* cond) {
        this->depth = depth;
        this->cond = cond;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class If : public AbStmt {
public:
    BinTerm* cond;

    If(int depth, BinTerm* cond) {
        this->depth = depth;
        this->cond = cond;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Return : public Stmt {
public:
    Term* term;

    Return(int depth, Term* term) {
        this->depth = depth;
        this->term = term;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Action : public Stmt {
public:
    Term* ali;
    string name;
    string arg;

    Action(int depth, const string& name, const string& arg, Term* ali) {
        this->depth = depth;
        this->ali = ali;
        this->arg = arg;
        this->name = name;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Break : public Stmt {
public:
    Break(int depth) {
        this->depth = depth;
    }

    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Continue : public Stmt {
public:
    Continue(int depth) {
        this->depth = depth;
    }

    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class PointTo : public Stmt {
public:
    string lhs;
    string rhs;

    PointTo(int depth, const string& lhs, const string& rhs) {
        this->depth = depth;
        this->lhs = lhs;
        this->rhs = rhs;
    }

    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

struct ProgramParser {
    stack<Stmt*> stk;
    int currdepth() {
        if (!stk.empty()) {
            return stk.top()->depth;
        }
        return -1;
    }
    bool absorb() {
        int olddepth = currdepth();
        vector<Stmt*> stage;
        while (olddepth == currdepth()) {
            Stmt* top = stk.top();
            stage.push_back(top);
            stk.pop();
        } 
        reverse(stage.begin(), stage.end());
        if (stk.empty()) return false;
        AbStmt* abtop = dynamic_cast<AbStmt*>(stk.top());
        if (abtop != nullptr) {
            abtop->body = stage;
        } else {
            return false;
        }
        return true;
    }
    bool readStmt(Stmt* stmt) {
        if (stmt == nullptr) return false;
        while (currdepth() > stmt->depth) {
            if (!absorb()) return false;
        } 
        if (stmt->depth > currdepth() + 1) return false;
        stk.push(stmt);
        return true;
    }
    bool finalize(vector<Stmt*>& v) {
        while (currdepth() > 0) {
            if (!absorb()) return false;
        } 
        while (!stk.empty()) {
            v.push_back(stk.top());
            stk.pop();
        }
        reverse(v.begin(), v.end());
        return true;
    }

    Term* parseTerm(const string& str) {
        if (isalpha((unsigned char)str[0]) || str[0]=='_') {
            return new Id(str);
        }
        int val;
        if (!parseNat(str, val)) return nullptr; 
        return new Lit(val);
    }

    BinTerm* parseBinTerm(const vector<string>& vec) {
        if (vec.size() % 2 == 0) {
            return nullptr;
        } 
        Term* term = parseTerm(vec[0]);
        if (term == nullptr) return nullptr;
        if (vec.size() == 1) {
            return term;
        }
        string op = vec[1];
        if (op != "+" && op != "-" && op != "*" && op != "==" && op != "/") {
            return nullptr;
        }
        vector<string> newvec(vec.begin()+2, vec.end());
        BinTerm* bt = parseBinTerm(newvec);
        if (bt == nullptr) return nullptr;
        return new BinOp(term, bt, op);
    }

    Expr* parseExpr(const vector<string>& raw) {
        if (raw.empty()) return nullptr;
        if (raw.size()==1) {
            return parseTerm(raw[0]);
        } 
        if (raw.size()==2 && (raw[1] == "++" || raw[1] == "--")) {
            return new UnOp(raw[0], raw[1]);
        }
        if (raw.size()==2 && raw[0] == "!") {
            return new UnOp(raw[1], raw[0]);
        }
        if (raw.size()==2 && raw[0] == "malloc") {
            Term* t = parseTerm(raw[1]);
            if (t == nullptr) return nullptr;
            return new Pointer(t);
        }
        if (raw.size() >= 3) {
            const string& firstOp = raw[1];
            if (firstOp == "+" || firstOp == "-" || firstOp == "*" || firstOp == "==" || firstOp == "/") {
                Term* term = parseTerm(raw[0]);
                if (term == nullptr) return nullptr;
                vector<string> newvec(raw.begin()+2, raw.end());
                BinTerm* binterm = parseBinTerm(newvec);
                if (binterm == nullptr) return nullptr;
                return new BinOp(term, binterm, raw[1]);
            }  
        }
        string name = raw[0];
        vector<Term*> terms;
        for (int i=1; i<(int)raw.size(); i++) {
            Term* t = parseTerm(raw[i]);
                if (t == nullptr) {
                    for (Term* done : terms) delete done;  
                    return nullptr;
                }
            terms.push_back(t);
        }
        Call* result = new Call(name, terms);
        return result;
    }

    Stmt* lineToStmt(const string& str) {
        int tabcount = 0;
        while (tabcount < (int)str.length() && str[tabcount]=='\t') {
            tabcount++;
        }
        string untabline = str.substr(tabcount);
        istringstream iss(untabline);
        vector<string> tokens;
        string token;
        while (iss >> token) {
            tokens.push_back(token);
        }
        if (tokens.empty()) return nullptr;
        bool isDebug = false;
        if (tokens[0]=="[Debug]") {
            tokens.erase(tokens.begin());
            if (tokens.empty()) return nullptr;
            isDebug = true;
        }
        if (tokens[0]=="FOR") {
            if (tokens.size()!=3) return nullptr;
            Term* t = parseTerm(tokens[2]);
            if (t == nullptr) return nullptr;
            For* result = new For(tabcount, tokens[1], t);
            result->marked = isDebug;
            return result;
        } else 
        if (tokens[0]=="WHILE") {
            if (tokens.size()!=2) return nullptr;
            Term* t = parseTerm(tokens[1]);
            if (t == nullptr) return nullptr;
            While* result = new While(tabcount, t);
            result->marked = isDebug;
            return result;
        } else
        if (tokens[0] == "BREAK") {
            if (tokens.size()!=1) return nullptr;
            Break* result = new Break(tabcount);
            result->marked = isDebug;
            return result;
        }
        if (tokens[0] == "CONTINUE") {
            if (tokens.size()!=1) return nullptr;
            Continue* result = new Continue(tabcount);
            result->marked = isDebug;
            return result;
        }
        if (tokens[0]=="IF") {
            if (tokens.size()!=2) return nullptr;
            tokens.erase(tokens.begin());
            BinTerm* bt = parseBinTerm(tokens);
            if (bt == nullptr) return nullptr;
            If* result = new If(tabcount, bt);
            result->marked = isDebug;
            return result;
        } else
        if (tokens[0]=="RETURN") {
            if (tokens.size()>2) return nullptr;
            Return* result;
            if (tokens.size()==2) {
                Term* t = parseTerm(tokens[1]);
                if (t == nullptr) return nullptr;
                result = new Return(tabcount, t);
            } else {
                result = new Return(tabcount, nullptr);
            }
            result->marked = isDebug;
            return result;
        } else
        if (tokens[0]=="=") { //call 
            tokens.erase(tokens.begin());
            Expr* e = parseExpr(tokens);
            if (e == nullptr) return nullptr;
            Assign* result = new Assign(tabcount, "", e);
            result->marked = isDebug;
            return result;
        } else
        if (tokens[0] == "ACT") {
            if (tokens.size()!=4) return nullptr;
            Term* t = parseTerm(tokens[3]);
            if (t == nullptr) return nullptr;
            Action* result = new Action(tabcount, tokens[1], tokens[2], t);
            result->marked = isDebug;
            return result;
        } else {
            if (tokens.size()>=2 && tokens[1]=="=") {
                string lhs = tokens[0];
                tokens.erase(tokens.begin());
                tokens.erase(tokens.begin());
                Expr* e = parseExpr(tokens);
                if (e == nullptr) return nullptr;
                Assign* result = new Assign(tabcount, lhs, e);
                result->marked = isDebug;
                return result;
            }
            else if (tokens.size()==3 && tokens[1]=="->") {
                PointTo* result = new PointTo(tabcount, tokens[0], tokens[2]);
                result->marked = isDebug;
                return result;
            }
            else {
                if (tabcount!=0) return nullptr;
                string funname = tokens[0];
                tokens.erase(tokens.begin());
                Fundecl* result;
                if (funname == "main" && tokens.size()==2 && tokens[0]=="argc" && tokens[1]=="argv") {
                    result = new Fundecl("main", tokens, -1);
                } else {
                    result = new Fundecl(funname, tokens, tokens.size());
                }
                if (isDebug) {
                    cout << "Warning: You are not supposed to debug a whole function\n";
                }
                return result;
            }
        }
    }
};

Program fileToProgram(const string& path) {
    if (path.length()<=3) return Program("");
    string tail = path.substr(path.length()-3, 3);
    if (tail != ".qn") {
        cerr << "Use extension .qn\n";
        return Program("");
    }
    std::ifstream file(path);
    string dirPath = path.substr(0, path.length()-3) + ".minsky" + "/";
    if (!file.is_open()) {
        std::cerr << "Cannot open file\n";
        return Program(dirPath);
    }
    ProgramParser parser = ProgramParser();
    std::string line;
    int lineno = 0;
    vector<int> input;
    bool hasInput = false; 
    while (getline(file, line)) {
        lineno++;
        line = line.substr(0, line.find("//"));
        if (isBlank(line)) continue;
        istringstream iss(line);
        string first;
        iss >> first;
        if (first == "[Input]") {
            if (hasInput) {
                cerr << "Syntax error on line " << lineno << "\n";
                return Program(dirPath);
            }
            string tok;
            while (iss >> tok) {
                int val;
                if (!parseNat(tok, val)) {   
                    cerr << "Syntax error on line " << lineno << "\n";
                    return Program(dirPath);
                }
                input.push_back(val);
            }
            hasInput = true;
            continue;  
        }
        if (!parser.readStmt(parser.lineToStmt(line))) {
            cerr << "Syntax error on line " << lineno << "\n";
            return Program(dirPath);
        }
    }
    file.close();
    vector<Stmt*> result;
    if (!parser.finalize(result)) {
        cerr << "finalize failed\n";
        return Program(dirPath);
    }
    return Program(dirPath, result, input, hasInput);
}

enum class Type {
    FUNCTION,
    VARIABLE,
    POINTER
};

enum class Mode {
    WRITE,
    READ,
    DEFINE
};

struct Symbol {
    string name;
    Type typ;
    int index;

    Symbol(const string& name, Type typ, int index) {
        this->name = name;
        this->typ = typ;
        this->index = index;
    }
};

class Frame {
public:
    vector<Symbol> env;
    stack<int> labels;
    stack<int> skiplines;
    stack<vector<int>> breaklines;
    stack<vector<int>> contlines;
    vector<int> debugBreaks;
    
    MinskyEmitter* emit;
    int currlabel;

    Frame() {
        currlabel = FREE_INDEX;
        emit = nullptr;
    }

    int lookupFun(const string& name) {
        for (int i=0; i<(int)env.size(); i++) {
            if (name == env[i].name && env[i].typ == Type::FUNCTION) {
                return env[i].index;
            }
        }
        throw CompileError("Undeclared function " + name);
    }

    int lookupVar(const string& name, Type& typ) {
        for (int i=(int)env.size()-1; i>=0; i--) {
            if (name == env[i].name && env[i].typ != Type::FUNCTION) {
                typ = env[i].typ;
                return env[i].index;
            }
        }
        return -1;
    }

    int resolveVar(const string& name, Mode m, Type& typ) {
        int peek = lookupVar(name, typ);
        if (m==Mode::DEFINE) {
            if (peek>=0) {
                throw CompileError("Redeclared " + name);
            }
            else {
                int newlabel = getlabel();
                env.emplace_back(name, Type::VARIABLE, newlabel);
                typ = Type::VARIABLE;
                return newlabel;
            }
        }
        else if (m==Mode::READ) {
            if (peek<0) {
                throw CompileError("Undeclared " + name);
            }
            else {
                return peek;
            }
        }
        else { //WRITE
            if (peek>=0) {
                return peek;
            }
            else {
                int newlabel = getlabel();
                env.emplace_back(name, Type::VARIABLE, newlabel);
                typ = Type::VARIABLE;
                return newlabel;
            }
        }
    }

    int getline() const {
        return emit->lin;
    }

    int getlabel() {
        return currlabel++;
    }

    int enterForLoop(const string& cname) {
        labels.push(currlabel);
        int countup = getlabel();
        int countdown = getlabel();
        env.emplace_back(cname, Type::VARIABLE, countup);
        breaklines.push(vector<int>());
        contlines.push(vector<int>());
        return countdown;
    }

    void enterWhileLoop() {
        labels.push(currlabel);
        breaklines.push(vector<int>());
        contlines.push(vector<int>());
    }

    void exitLoop(int cont) {
        int lastlabel = labels.top();
        labels.pop();
        skiplines.pop();
        env.erase(std::remove_if(env.begin(), env.end(), [lastlabel](const Symbol& x) {
            return x.typ != Type::FUNCTION && x.index >= lastlabel;
        }), env.end());
        int final_line = getline();
        emit->emitCOPY(2,lastlabel);
        for (auto& it : breaklines.top()) {
            emit->emit_edit(emit->getJZDEC(2, final_line), it);
        }
        breaklines.pop();
        for (auto& it : contlines.top()) {
            emit->emit_edit(emit->getJZDEC(2, cont), it);
        }
        contlines.pop();
    }

    void skipLine() {
        skiplines.push(getline());
        emit->emit_skip();
    }
};

struct CodeGenerator : Visitor {
    string dir = "";
    bool gen(Program p) {
        if (!p.success) {
            throw CompileError("Syntax error detected");
        }
        dir = p.dirpath;
        filesystem::remove_all(dir);
        if (!filesystem::create_directory(dir)) {
            cerr << "Creation failed" << "\n";
            return false;
        }
        vector<Symbol> sym;
        for (int i=0; i<(int)p.decls.size(); i++) {
            string tmp = p.decls[i].name;
            bool flag = false;
            for (int j=0; j<(int)sym.size(); j++) {
                if (tmp == sym[j].name) {
                    flag = true;
                }
            }
            if (flag) {
                throw CompileError("Redeclared function " + tmp);
            } else {
                if (tmp == "main") {
                    if (p.decls[i].paramCount<0) {
                        p.decls[i].paramCount = p.input.size();
                    } else
                    if (p.input.size() != p.decls[i].paramCount) {
                        throw CompileError("Expected " + to_string((int)p.decls[i].paramCount) + " inputs");
                    }
                }
                sym.emplace_back(p.decls[i].name, Type::FUNCTION, p.decls[i].paramCount);
            }
        }
        for (int i=0; i<(int)p.decls.size(); i++) {
            Frame o = Frame();
            o.env = sym;
            o.labels.push(o.currlabel);
            visit(p.decls[i], o);
        }
        
        string filebuf;
        for (int i=0; i<FREE_INDEX-1; i++) {
            filebuf += "0 ";
        }
        if (p.hasinput) {
            for (int i=0; i<(int)p.input.size(); i++) {
                filebuf += to_string(p.input[i]) + " ";
            }
        }
        ofstream file(p.dirpath + "1nput.txt");
        file << filebuf;
        file.close();
        return true;
    }
    void visit(Fundecl& ast, Frame& o) {
        string path = dir + ast.name;
        o.emit = new MinskyEmitter(path);
        o.emit->path = path;
        if (ast.name == "main" && ast.params.size()==2 && ast.params[0]=="argc" && ast.params[1]=="argv") {
            int base = o.currlabel;
            for (int i=0; i<ast.paramCount; i++) o.getlabel();
            int index1 = o.getlabel();
            o.env.emplace_back("argc", Type::VARIABLE, index1);
            int index2 = o.getlabel();
            o.env.emplace_back("argv", Type::POINTER, index2);
            o.emit->emitVAL(index1, ast.paramCount);
            o.emit->emitVAL(index2, base);
        } else {
            for (int i=0; i<(int)ast.params.size(); i++) {
                Type typ;
                o.resolveVar(ast.params[i], Mode::DEFINE, typ);
            }
        }
        if (ast.name[0]=='.' && ast.params.size()==2)
            o.env.back().typ = Type::POINTER;
        for (int i=0; i<(int)ast.body.size(); i++) {
            if (ast.name == "main" && ast.body[i]->marked) {
                o.debugBreaks.push_back(o.getline());
            }
            ast.body[i]->accept(*this, o);
            if (ast.name == "main" && ast.body[i]->marked) {
                o.debugBreaks.push_back(o.getline());
            }
        }
        o.emit->emitHALT();
        if (ast.name == "main") {
            if (o.debugBreaks.size()>=2 && o.debugBreaks[0]!=o.debugBreaks[1]) {
                string& s1 = o.emit->buffer[o.debugBreaks[0]-1]; 
                string& s2 = o.emit->buffer[o.debugBreaks[1]-1]; 
                s1 = "> " + s1;
                s2 = "> " + s2;
            } else if (!o.debugBreaks.empty()) {
                string& s1 = o.emit->buffer[o.debugBreaks[0]-1]; 
                s1 = "> " + s1;
            }
        }
        o.emit->emit_flush();
        delete o.emit;
        o.emit = nullptr;
    }
    void visit(For& ast, Frame& o) {
        int downindex;
        if (typeid(*ast.init) == typeid(Id)) {
            Id* t = static_cast<Id*>(ast.init);
            Type typ;
            int srcindex = o.resolveVar(t->name, Mode::READ, typ);
            bool isp = typ == Type::POINTER;
            downindex = o.enterForLoop(ast.counter);
            o.emit->emitCOPY(srcindex, downindex, isp);
        } else {
            Lit* lit = static_cast<Lit*>(ast.init);
            int val = lit->value;
            downindex = o.enterForLoop(ast.counter);
            o.emit->emitVAL(downindex, val);
        }

        o.skipLine();
        for (int i=0; i<(int)ast.body.size(); i++) {
            ast.body[i]->accept(*this, o);
        }
        int conttarget = o.getline();
        o.emit->emitINC(downindex-1);
        int ifline = o.skiplines.top();
        o.emit->emitJZDEC(2, ifline);
        o.emit->emit_edit(o.emit->getJZDEC(downindex, o.getline()), ifline);
        o.exitLoop(conttarget);
    }
    void visit(While& ast, Frame& o) {
        o.enterWhileLoop();
        int conttarget = o.getline();
        evaluateTerm(ast.cond, o);
        o.skipLine();
        o.emit->emitCOPY(2,3);
        for (int i=0; i<(int)ast.body.size(); i++) {
            ast.body[i]->accept(*this, o);
        }
        int ifline = o.skiplines.top();
        o.emit->emitJZDEC(2, conttarget);
        evaluateTerm(ast.cond, o);
        o.emit->emit_edit(o.emit->getJZDEC(3, o.getline()), ifline);
        o.emit->emitCOPY(2,3);
        o.exitLoop(conttarget);
    }
    void visit(If& ast, Frame& o) {
        size_t mark = o.env.size(); 
        evaluateBinTerm(ast.cond, o);
        o.skipLine();
        o.emit->emitCOPY(2,1);
        for (int i=0; i<(int)ast.body.size(); i++) {
            ast.body[i]->accept(*this, o);
        }
        int ifline = o.skiplines.top();
        o.emit->emit_edit(o.emit->getJZDEC(1, o.getline()), ifline);
        o.skiplines.pop();
        o.env.erase(o.env.begin() + mark, o.env.end());
    }


    void visit(Return& ast, Frame& o) {
        if (ast.term != nullptr) {
            visitTerm(ast.term, o, 1);
        }
        o.emit->emitHALT();
    }
    void visit(Call& ast, Frame& o) {
        if (ast.name == "print") {
            if ((int)ast.args.size() > 1) {
                throw CompileError("Function print expected 0 or 1 arg");
            }
            if (ast.args.empty()) {
                o.emit->emitSUBROUTINE(4, "/print");
                return;
            }
            evaluateTerm(ast.args[0], o);
            o.emit->emitSUBROUTINE(3, "/print", 0);
            o.emit->emitCOPY(2, 3);
            return;
        }
        int argcount = o.lookupFun(ast.name);
        if ((int)ast.args.size() != argcount) {
            throw CompileError("Function " + ast.name + " expected " + to_string(argcount) + " arg");
        } 
        int oldlabel = o.currlabel;
        if (argcount >= 1) {
            for (int i=0; i<argcount; i++) {
                o.getlabel();
                o.emit->emitCOPY(FREE_INDEX+i, oldlabel+i);
            }
            for (int i=0; i< argcount; i++) {
                if (typeid(*ast.args[i])==typeid(Id)) {
                    Id* expr = static_cast<Id*>(ast.args[i]);
                    Type typ;
                    int srcindex = o.resolveVar(expr->name, Mode::READ, typ);
                    bool isp = typ == Type::POINTER;
                    if (isp) {
                        throw CompileError("Pointers are not allowed in normal calls. Try using actions.");
                    }
                    o.emit->emitCOPY((srcindex < argcount + FREE_INDEX) ? srcindex + oldlabel - FREE_INDEX : srcindex, FREE_INDEX+i);
                } else { //Lit
                    Lit* expr = static_cast<Lit*>(ast.args[i]);
                    int val = expr->value;
                    o.emit->emitVAL(FREE_INDEX+i, val);
                }
            }
            o.emit->emitSUBROUTINE(3, ast.name, argcount+FREE_INDEX-1);
            for (int i=0; i<argcount; i++) {
                o.emit->emitCOPY(oldlabel+i, FREE_INDEX+i);
                o.emit->emitCOPY(2, oldlabel+i);
            }
            o.currlabel -= argcount;
        } else {
            o.emit->emitSUBROUTINE(3, ast.name, argcount+FREE_INDEX-1);
        } 
    }
    void visit(Assign& ast, Frame& o) {
        int leftindex;
        bool ispl = false;
        if (typeid(*ast.rhs) == typeid(Pointer)) {
            Type typ;
            Pointer* rightexpr = static_cast<Pointer*>(ast.rhs);
            leftindex = o.lookupVar(ast.lhs, typ);
            if (leftindex > 0 && typ != Type::POINTER) {
                throw CompileError("Type mismatched. Cannot allocate a non-pointer");
            }
            if (leftindex < 0) {
                leftindex = o.getlabel();
                o.env.emplace_back(ast.lhs, Type::POINTER, leftindex);
            }
            int base = o.currlabel;
            o.emit->emitVAL(leftindex, base);
            evaluateTerm(rightexpr->ref, o);
            o.emit->emitSUBROUTINE(3, "/alloc", 0, true); 
            o.emit->emitCOPY(2,3);
            o.emit->emitCOPY(1, leftindex);   
            return;
        }
        if (ast.lhs.empty()) leftindex = 4;
        else {
            Type typ;
            leftindex = o.resolveVar(ast.lhs, Mode::WRITE, typ);
            ispl = typ == Type::POINTER;
        }
        if (typeid(*ast.rhs) == typeid(Call)) {
            Call* expr = static_cast<Call*>(ast.rhs);
            expr->accept(*this, o);
            if (expr->name != "print") {
                o.emit->emitCOPY(3, leftindex, false, ispl);
                o.emit->emitCOPY(2, 3);
            }
        } else if (typeid(*ast.rhs) == typeid(Lit)) {
            Lit* expr = static_cast<Lit*>(ast.rhs);
            int num = expr->value;
            o.emit->emitVAL(leftindex, num, ispl);
        } else if (typeid(*ast.rhs) == typeid(Id)) {
            Id* expr = static_cast<Id*>(ast.rhs);
            Type typ;
            int rightindex = o.lookupVar(expr->name, typ);
            bool isp = typ == Type::POINTER;
            if (rightindex>0) {
                o.emit->emitCOPY(rightindex, leftindex, isp, ispl);
                return;
            }
            if (expr->name == "print") {
                o.emit->emitSUBROUTINE(4, "/print");
            } 
            else {
                rightindex = o.lookupFun(expr->name);
                if (rightindex>0) {
                    throw CompileError("Attempted to call " + expr->name + " with 0 arg");
                }
                o.emit->emitSUBROUTINE(leftindex, expr->name, rightindex+FREE_INDEX-1, ispl);
            }

        } else if (typeid(*ast.rhs) == typeid(UnOp)) {
            UnOp* expr = static_cast<UnOp*>(ast.rhs);
            Type typ;
            int rightindex = o.resolveVar(expr->name, Mode::READ, typ);
            bool isp = typ == Type::POINTER;
            if (expr->op == "!") {
                o.emit->emitNOT(rightindex, isp);
                o.emit->emitCOPY(1, leftindex, false, ispl);
                return;
            }
            o.emit->emitCOPY(rightindex, leftindex, isp, ispl);
            if (expr->op == "++") {
                o.emit->emitINC(rightindex);
            } else {
                int line = o.getline();
                o.emit->emitJZDEC(rightindex, line+1);
            }
        } else { //BinTerm
            BinTerm* expr = static_cast<BinTerm*>(ast.rhs);
            evaluateBinTerm(expr, o);
            o.emit->emitCOPY(1, leftindex, false, ispl);
        }
    }

    void visit(Action& ast, Frame& o) {
        int argcount = o.lookupFun(ast.name);
        if (argcount != 2 || ast.name[0] != '.') {
            throw CompileError("This function (" + ast.name + ") is not an action");
        }
        Type typ;
        int srcIndex = o.resolveVar(ast.arg, Mode::READ, typ);
        if (typ != Type::POINTER) {
            throw CompileError(ast.arg + " is not a pointer");
        }
        evaluateTerm(ast.ali, o);
        o.emit->emitACTION(srcIndex, ast.name, 3);
        o.emit->emitCOPY(2,3);
    }

    void visit(Break& ast, Frame& o) {
        if (o.breaklines.empty()) {
            throw CompileError("Invalid control flow (break)");
        }
        o.breaklines.top().push_back(o.getline());
        o.emit->emit_skip();
    }

    void visit(Continue& ast, Frame& o) {
        if (o.contlines.empty()) {
            throw CompileError("Invalid control flow (continue)");
        }
        o.contlines.top().push_back(o.getline());
        o.emit->emit_skip();
    }

    void visit(PointTo& ast, Frame& o) {
        Type srctyp;
        int srcindex = o.resolveVar(ast.lhs, Mode::READ, srctyp);
        if (srctyp != Type::POINTER) {
            throw CompileError("Cannot let non-pointer point to something");
        }
        Type desttyp;
        int destindex = o.resolveVar(ast.rhs, Mode::READ, desttyp);
        if (desttyp == Type::VARIABLE) {
            o.emit->emitVAL(srcindex, destindex);
        }
        else if (desttyp == Type::POINTER) {
            o.emit->emitCOPY(destindex, srcindex);
        }
    }

    void visitTerm(Term* t, Frame& o, int index) {
        if (typeid(*t)==typeid(Id)) {
            Id* expr = static_cast<Id*>(t);
            Type typ;
            int srcindex = o.resolveVar(expr->name, Mode::READ, typ);
            bool isp = typ == Type::POINTER;
            o.emit->emitCOPY(srcindex, index, isp);
        } else { //Lit
            Lit* expr = static_cast<Lit*>(t);
            o.emit->emitVAL(index, expr->value);
        }
    }

    int evaluateTerm(Term* t, Frame& o) {
        if (typeid(*t)==typeid(Id)) {
            Id* expr = static_cast<Id*>(t);
            Type typ;
            int srcindex = o.resolveVar(expr->name, Mode::READ, typ);
            bool isp = typ == Type::POINTER;
            o.emit->emitCOPY(srcindex, 3, isp);
        } else { //Lit
            Lit* expr = static_cast<Lit*>(t);
            o.emit->emitVAL(3, expr->value);
        }
        return 3;
    }

    int evaluateBinTerm(BinTerm* bt, Frame& o) {
        if (dynamic_cast<BinOp*>(bt) == nullptr) {
            Term* t = static_cast<Term*>(bt);
            evaluateTerm(t, o);
            o.emit->emitCOPY(3, 1);
            o.emit->emitCOPY(2, 3);
        }
        else { //BinOp
            BinOp* b = static_cast<BinOp*>(bt);
            evaluateBinTerm(b->right, o);
            evaluateTerm(b->left, o);
            o.emit->emitBINARY(3, 1, b->op);
            o.emit->emitCOPY(2, 3);
        }
        return 1;
    }

};

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "2 arguments required\n";
        return 1;
    }
    string path = argv[1];
    CodeGenerator codegen = CodeGenerator();
    try {
        codegen.gen(fileToProgram(path));
    } catch (const CompileError& e) {
        cerr << "Compilation failed: " << e.what() << "\n";
        return 1;
    }
    return 0;
}