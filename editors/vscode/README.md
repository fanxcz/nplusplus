# N++ Language Support for Visual Studio Code

**Author and maintainer:** [fanxcz](https://github.com/fanxcz)

This extension associates .npp files with the N++ language, provides syntax highlighting and snippets, and starts the language server through the npp lsp command.

## Requirements

Install the N++ compiler separately. The extension does not contain npp, a runtime, or a compiler toolchain.

Make sure npp is available on PATH, or set npp.serverPath to the full executable or launcher path.

## Current language features

The extension currently includes syntax highlighting, snippets, diagnostics, keyword and builtin completion, struct-field and enum-variant completion, signature help, hover, go-to-definition, references, rename, document symbols, workspace symbol search, document/range formatting, and quick fixes for common unknown-name diagnostics.

The language server is not a full compiler-backed semantic index. Resolution is best-effort; imported aliases and arbitrary nested member-expression type inference have limitations. A debugger adapter and inlay hints are not included.

## Install from a VSIX

The extension is not currently published to the Visual Studio Code Marketplace. Build and install the VSIX locally.

Requirements: Node.js and npm.

~~~sh
cd editors/vscode
npm install
npx --yes @vscode/vsce package
~~~

The package metadata currently declares version 2.1.2. The generated file is named according to the package manifest.

Install from the command line:

~~~sh
code --install-extension fanxcz.npp-language-1.0.0.vsix
~~~

Or in VS Code:

1. Open the Command Palette.
2. Select Extensions: Install from VSIX...
3. Choose the generated .vsix.
4. Reload the editor and open a .npp file.

## Settings and commands

npp.serverPath overrides the executable used to launch the language server.

Example settings.json:

~~~json
{
  "npp.serverPath": "C:\\N++\\npp.exe"
}
~~~

The command N++: Show Language Server Output opens the language-server output channel. When startup fails, run npp lsp in a terminal and inspect the output channel.

## Development

~~~sh
cd editors/vscode
npm install
npm test
~~~

The extension source is extension.js; the package metadata and dependencies are in package.json.
