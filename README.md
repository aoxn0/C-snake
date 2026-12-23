
# snake

A simple Snake game for the terminal, written in pure C (C99). No ncurses, no dependencies. Just the standard library and POSIX termios.

```
 SNAKE   score: 20
+------------------------------+
|                              |
|        *                     |
|                              |
|           ooooO              |
|                              |
+------------------------------+
```

## Build & play

```sh
make
./snake
```

Works on Linux and macOS. On Windows, use WSL.

## Controls

| Key            | Action  |
|----------------|---------|
| Arrow keys / WASD | Move |
| r              | Restart after game over |
| q              | Quit    |

## How it works

- The snake is a fixed array of points; each step shifts it with `memmove`.
- The terminal is switched to non-canonical, non-blocking mode with `termios`, and restored on exit.
- The game speeds up as your score grows.

## Project layout

```
.
├── src/main.c
├── Makefile
├── index.html   # optional showcase page with a playable browser demo
└── README.md
```

## License

MIT
