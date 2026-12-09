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

#define FREE_INDEX 5

using namespace std;

static const int MAX_LIT = 256;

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
    void emitCOPY(int a, int b, bool isp = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        buffer.push_back("c." + p + to_string(a) + "." + to_string(b) + "\n");
    }
    void emitSUBROUTINE(int r, string path, bool isp = false) {
        lin++;
        string p = "";
        if (isp) p = "*";
        string reg = "";
        if (r>0) reg = to_string(r);
        buffer.push_back("s." + p + reg + "." + path + "\n");
    }
    void emitHALT() {
        lin++;
        buffer.push_back("h..\n");
    }

    string getJZDEC(int r, int l) {
        return "j." + to_string(r) + "." + to_string(l) + "\n";
    }

    string getSUBROUTINE(int r, string path) {
        return "s." + to_string(r) + "." + path + "\n";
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

class Visitor {
public:
    virtual void visit(For& ast, Frame& o) = 0;
    virtual void visit(While& ast, Frame& o) = 0;
    virtual void visit(If& ast, Frame& o) = 0;
    virtual void visit(Fundecl& ast, Frame& o) = 0;
    virtual void visit(Assign& ast, Frame& o) = 0;
    virtual void visit(Return& ast, Frame& o) = 0;
    virtual void visit(Lit& ast, Frame& o) = 0;
    virtual void visit(Id& ast, Frame& o) = 0;
    virtual void visit(Call& ast, Frame& o) = 0;
    virtual ~Visitor() = default;
};

class AST {
public:
    virtual void accept(Visitor& v, Frame& o) = 0;
    virtual ~AST() = default;
};

class Expr : public AST {
public:
    virtual ~Expr() = default;
};

class Id : public Expr {
public:
    string name;

    Id(const string& name) {this->name = name;}
    // deprecated
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Lit : public Expr {
public:
    int value;

    Lit(int val) {this->value = val;}
    //deprecated
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Call : public Expr {
public:
    string name;
    vector<string> args;

    Call(const string& name, const vector<string>& args) {
        this->name = name;
        this->args = args;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Stmt : public AST {
public:
    int depth;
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

    Fundecl(const string& name, const vector<string>& params) {
        this->depth = 0;
        this->name = name;
        this->params = params;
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
    string init;

    For(int depth, const string& counter, const string& init) {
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
    string cond;

    While(int depth, const string& cond) {
        this->depth = depth;
        this->cond = cond;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class If : public AbStmt {
public:
    string cond;

    If(int depth, const string& cond) {
        this->depth = depth;
        this->cond = cond;
    }
    void accept(Visitor& v, Frame& o) override {
        v.visit(*this, o);
    }
};

class Return : public Stmt {
public:
    string ret;

    Return(int depth, const string& ret) {
        this->depth = depth;
        this->ret = ret;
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
    Expr* parseExpr(const vector<string>& raw) {
        if (raw.empty()) return nullptr;
        if (raw.size()==1) {
            const string& t = raw[0];
            if (isalpha((unsigned char)t[0]) || t[0]=='_') {
                return new Id(t);
            }
            int val;
            if (!parseNat(t, val, MAX_LIT)) return nullptr; 
            return new Lit(val);
        } 
        string name = raw[0];
        vector<string> copy;
        copy.assign(raw.begin()+1, raw.end());
        Call* result = new Call(name, copy);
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
        if (tokens[0]=="FOR") {
            if (tokens.size()!=3) return nullptr;
            For* result = new For(tabcount, tokens[1], tokens[2]);
            return result;
        } else 
        if (tokens[0]=="WHILE") {
            if (tokens.size()!=2) return nullptr;
            While* result = new While(tabcount, tokens[1]);
            return result;
        } else
        if (tokens[0]=="IF") {
            if (tokens.size()!=2) return nullptr;
            If* result = new If(tabcount, tokens[1]);
            return result;
        } else
        if (tokens[0]=="RETURN") {
            if (tokens.size()!=2) return nullptr;
            Return* result = new Return(tabcount, tokens[1]);
            return result;
        } else
        if (tokens[0]=="=") { //call 
            tokens.erase(tokens.begin());
            Expr* e = parseExpr(tokens);
            if (e == nullptr) return nullptr;
            Assign* result = new Assign(tabcount, "", e);
            return result;
        } else {
            if (tokens.size()>=2 && tokens[1]=="=") {
                string lhs = tokens[0];
                tokens.erase(tokens.begin());
                tokens.erase(tokens.begin());
                Expr* e = parseExpr(tokens);
                if (e == nullptr) return nullptr;
                Assign* result = new Assign(tabcount, lhs, e);
                return result;
            }
            else {
                if (tabcount!=0) return nullptr;
                string funname = tokens[0];
                tokens.erase(tokens.begin());
                Fundecl* result = new Fundecl(funname, tokens);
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
    string dirPath = path.substr(0, path.length()-3) + "/";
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
    VARIABLE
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

    int lookupVar(const string& name) {
        for (int i=(int)env.size()-1; i>=0; i--) {
            if (name == env[i].name && env[i].typ == Type::VARIABLE) {
                return env[i].index;
            }
        }
        return -1;
    }

    int resolveVar(const string& name, Mode m) {
        int peek = lookupVar(name);
        if (m==Mode::DEFINE) {
            if (peek>=0) {
                throw CompileError("Redeclared " + name);
            }
            else {
                int newlabel = getlabel();
                env.emplace_back(name, Type::VARIABLE, newlabel);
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
                return newlabel;
            }
        }
    }

    int getline() {
        return emit->lin;
    }

    int getlabel() {
        return currlabel++;
    }

    int enterForLoop(const string& cname) {
        labels.push(currlabel);
        skipLine();
        int countup = getlabel();
        int countdown = getlabel();
        env.emplace_back(cname, Type::VARIABLE, countup);
        return countdown;
    }

    void enterWhileLoop() {
        labels.push(currlabel);
        skipLine();
    }

    void exitLoop() {
        int lastlabel = labels.top();
        labels.pop();
        skiplines.pop();
        env.erase(std::remove_if(env.begin(), env.end(), [lastlabel](const Symbol& x) {
            return x.typ == Type::VARIABLE && x.index >= lastlabel;
        }), env.end());
        if (currlabel>lastlabel) {
            emit->emitSUBROUTINE(currlabel-lastlabel, "/dealloc");
            emit->emit_edit(emit->getSUBROUTINE(currlabel-lastlabel, "/alloc"),skiplines.top());
            currlabel = lastlabel;
        }
        else {
            emit->emit_edit("c.2.2\n",skiplines.top());
        }
        skiplines.pop();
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
        if (!filesystem::create_directory(dir)) {
            cerr << "Already exists or creation failed" << "\n";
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
                    if (p.input.size() != p.decls[i].params.size()) {
                        throw CompileError("Expected " + to_string((int)p.decls[i].params.size()) + " inputs");
                    }
                }
                sym.emplace_back(p.decls[i].name, Type::FUNCTION, p.decls[i].params.size());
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
        ofstream file(p.dirpath + "input.txt");
        file << filebuf;
        file.close();
        return true;
    }
    void visit(Fundecl& ast, Frame& o) {
        string path = dir + ast.name;
        o.emit = new MinskyEmitter(path);
        o.emit->path = path;
        for (int i=0; i<(int)ast.params.size(); i++) {
            o.resolveVar(ast.params[i], Mode::DEFINE);
        }
        for (int i=0; i<(int)ast.body.size(); i++) {
            ast.body[i]->accept(*this, o);
        }
        o.emit->emitHALT();
        o.emit->emit_flush();
        delete o.emit;
        o.emit = nullptr;
    }
    void visit(For& ast, Frame& o) {
        int srcindex = o.resolveVar(ast.init, Mode::READ);
        int downindex = o.enterForLoop(ast.counter);
        o.emit->emitCOPY(srcindex, downindex);
        o.skipLine();
        for (int i=0; i<(int)ast.body.size(); i++) {
            ast.body[i]->accept(*this, o);
        }
        o.emit->emitINC(downindex-1);
        int ifline = o.skiplines.top();
        o.emit->emitJZDEC(2, ifline);
        o.emit->emit_edit(o.emit->getJZDEC(downindex, o.getline()), ifline);
        o.exitLoop();
    }
    void visit(While& ast, Frame& o) {
        o.enterWhileLoop();
        int srcindex = o.resolveVar(ast.cond, Mode::READ);
        o.skipLine();
        o.emit->emitINC(srcindex);
        for (int i=0; i<(int)ast.body.size(); i++) {
            ast.body[i]->accept(*this, o);
        }
        int ifline = o.skiplines.top();
        o.emit->emitJZDEC(2, ifline);
        o.emit->emit_edit(o.emit->getJZDEC(srcindex, o.getline()), ifline);
        o.exitLoop();
    }
    void visit(If& ast, Frame& o) {
        int srcindex = o.resolveVar(ast.cond, Mode::READ);
        o.skipLine();
        o.emit->emitINC(srcindex); 
        for (int i=0; i<(int)ast.body.size(); i++) {
            ast.body[i]->accept(*this, o);
        }
        int ifline = o.skiplines.top();
        o.emit->emit_edit(o.emit->getJZDEC(srcindex, o.getline()), ifline);
        o.skiplines.pop();
    }
    void visit(Return& ast, Frame& o) {
        int srcindex = o.resolveVar(ast.ret, Mode::READ);
        o.emit->emitCOPY(srcindex,1);
        o.emit->emitHALT();
    }
    void visit(Lit& ast, Frame& o) {} //not used
    void visit(Id& ast, Frame& o) {} //not used
    void visit(Call& ast, Frame& o) {
        if (ast.name == "print") {
            if ((int)ast.args.size() > 1) {
                throw CompileError("Function print expected 0 or 1 arg");
            }
            if (ast.args.empty()) {
                o.emit->emitSUBROUTINE(0, "/print");
                return;
            }
            int srcindex = o.resolveVar(ast.args[0], Mode::READ);
            o.emit->emitSUBROUTINE(srcindex, "/print");
            return;
        }
        int argcount = o.lookupFun(ast.name);
        if ((int)ast.args.size() != argcount) {
            throw CompileError("Function " + ast.name + " expected " + to_string(argcount) + " arg");
        } 
        int oldlabel = o.currlabel;
        if (argcount >= 1) {
            o.emit->emitSUBROUTINE(argcount, "/alloc");
            for (int i=0; i<argcount; i++) {
                o.getlabel();
                o.emit->emitCOPY(FREE_INDEX+i, oldlabel+i);
            }
            for (int i=0; i< argcount; i++) {
                int srcindex = o.resolveVar(ast.args[i], Mode::READ);
                o.emit->emitCOPY((srcindex < argcount + FREE_INDEX) ? srcindex + oldlabel - FREE_INDEX : srcindex, FREE_INDEX+i);
            }
            o.emit->emitSUBROUTINE(3, ast.name);
            for (int i=0; i<argcount; i++) {
                o.emit->emitCOPY(oldlabel+i, FREE_INDEX+i);
            }
            o.emit->emitSUBROUTINE(argcount, "/dealloc");
            o.currlabel -= argcount;
        } else {
            o.emit->emitSUBROUTINE(3, ast.name);
        } 
    }
    void visit(Assign& ast, Frame& o) {
        int leftindex;
        if (ast.lhs.empty()) leftindex = 4;
        else {
            leftindex = o.resolveVar(ast.lhs, Mode::WRITE);
        }
        if (typeid(*ast.rhs) == typeid(Call)) {
            Call* expr = static_cast<Call*>(ast.rhs);
            expr->accept(*this, o);
            o.emit->emitCOPY(3, leftindex);
            o.emit->emitCOPY(2, 3);
        } else if (typeid(*ast.rhs) == typeid(Lit)) {
            Lit* expr = static_cast<Lit*>(ast.rhs);
            int num = expr->value;
            o.emit->emitCOPY(2, leftindex);
            for (int i=0; i<num; i++) {
                o.emit->emitINC(leftindex);
            }
        } else {
            Id* expr = static_cast<Id*>(ast.rhs);
            int rightindex = o.lookupVar(expr->name);
            if (rightindex>0) {
                o.emit->emitCOPY(rightindex, leftindex);
                return;
            }
            rightindex = o.lookupFun(expr->name);
            if (rightindex>0) {
                throw CompileError("Attempted to call " + expr->name + " with 0 arg");
            }
            if (expr->name == "print") {
                expr->name = "/print";
            }
            o.emit->emitSUBROUTINE(leftindex, expr->name);
        }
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