// A persistent integrated terminal for individual files and whole workspaces.
// Spawn with an argument vector. No shell command is constructed.
'use strict';
const vscode = require('vscode');
const { spawn } = require('node:child_process');
const { PassThrough, Writable } = require('node:stream');
const readline = require('node:readline');
const path = require('node:path');

function launch(exe, file, args, done, options = {}) {
  const output = new vscode.EventEmitter();
  let child,
    lines,
    input,
    closed = false,
    ended = false;
  const write = (s) => {
    if (!closed) output.fire(s.replace(/\r?\n/g, '\r\n'));
  };
  function finish(code, message) {
    if (ended) return;
    ended = true;
    lines?.close();
    input?.destroy();
    if (message) write('\n' + message);
    write('\n\x1b[90m[Caiman · ' + (code == null ? '실행 중지' : '종료 코드 ' + code) + ']\x1b[0m\r\n');
    done();
  }
  function stop() {
    if (child && !ended) {
      child.kill('SIGTERM');
      const grace = setTimeout(() => {
        if (!ended) child.kill('SIGKILL');
      }, 5000);
      grace.unref();
    }
  }
  const terminal = vscode.window.createTerminal({
    name: 'Caiman · ' + (options.label || path.basename(file)),
    iconPath: new vscode.ThemeIcon('terminal'),
    isTransient: true,
    pty: {
      onDidWrite: output.event,
      open() {
        if (closed) return;
        try {
          child = spawn(exe, options.arguments || [file, ...args], {
            cwd: options.cwd || path.dirname(file),
            env: options.env || process.env,
            stdio: 'pipe',
            windowsHide: true,
          });
        } catch (err) {
          finish(1, err.message);
          return;
        }
        input = new PassThrough();
        const echo = new Writable({
          write(chunk, encoding, next) {
            if (!closed) output.fire(chunk.toString());
            next();
          },
        });
        lines = readline.createInterface({
          input,
          output: echo,
          terminal: true,
          prompt: '',
          historySize: 40,
        });
        lines.on('line', (text) => {
          if (!ended && child.stdin.writable) child.stdin.write(text + '\n');
        });
        lines.on('SIGINT', stop);
        lines.on('close', () => {
          if (!ended) child.stdin.end();
        });
        child.stdin.on('error', (e) => {
          if (e.code !== 'EPIPE') write(e.message);
        });
        child.stdout.setEncoding('utf8').on('data', write);
        child.stderr.setEncoding('utf8').on('data', write);
        child.once('error', (err) => finish(1, err.message));
        child.once('close', (code) => finish(code));
      },
      handleInput(text) {
        if (!ended) input?.write(text);
      },
      close() {
        closed = true;
        stop();
        output.dispose();
        if (!child) finish(null);
      },
    },
  });
  terminal.show(true);
  return {
    file,
    terminal,
    stop,
    get ended() {
      return ended;
    },
  };
}
module.exports = { launch };
