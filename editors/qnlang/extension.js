const vscode = require('vscode');
const path = require('path');

let terminal;

function activate(context) {
  const disposable = vscode.commands.registerCommand('qn.runFile', async () => {
    const editor = vscode.window.activeTextEditor;
    if (!editor) return;

    await editor.document.save();

    const filePath = editor.document.fileName;
    const scriptPath = path.join(context.extensionPath, 'scripts', 'car.ps1');

    if (!terminal || terminal.exitStatus !== undefined) {
      // Open terminal in the workspace folder (where ./compile and ./run live)
      const workspaceFolder = vscode.workspace.workspaceFolders?.[0]?.uri.fsPath;
      terminal = vscode.window.createTerminal({
        name: 'QN',
        cwd: workspaceFolder || path.dirname(filePath)
      });
    }

    terminal.show(true);
    terminal.sendText(`powershell -NoProfile -ExecutionPolicy Bypass -File "${scriptPath}" "${filePath}"`);
  });

  context.subscriptions.push(disposable);
}

function deactivate() {}

module.exports = { activate, deactivate };