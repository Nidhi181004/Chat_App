import curses
import subprocess
import threading

messages = []
users = set()
input_buffer = ""
username = ""

def read_from_client(proc, stdscr):
    while True:
        line = proc.stdout.readline().strip()

        if line:
            if ":" in line:
                user, msg = line.split(":", 1)
                messages.append((user, msg))
                users.add(user)

def draw_ui(stdscr):
    stdscr.erase()
    h, w = stdscr.getmaxyx()

    user_panel_w = int(w * 0.25)

    # Header
    stdscr.addstr(0, 2, f"CHAT SYSTEM | Logged in: {username}", curses.A_BOLD)

    # Divider
    for i in range(1, h-3):
        stdscr.addch(i, user_panel_w, '|')

    # Users Panel
    stdscr.addstr(1, 2, "Users", curses.A_UNDERLINE)

    y = 2
    for u in list(users)[-10:]:
        stdscr.addstr(y, 2, u)
        y += 1

    # Chat Panel
    stdscr.addstr(1, user_panel_w + 2, "Chat", curses.A_UNDERLINE)

    chat_y = 2
    for user, msg in messages[-(h-6):]:
        if user == username:
            line = f"You:{msg}"
        else:
            line = f"{user}:{msg}"

        stdscr.addstr(chat_y, user_panel_w + 2, line[:w-user_panel_w-4])
        chat_y += 1

    # Input Box
    stdscr.hline(h-3, 0, '-', w)
    stdscr.addstr(h-2, 2, "Type message (Enter to send | Ctrl+C to exit)")
    stdscr.addstr(h-1, 2, "> " + input_buffer)

    stdscr.refresh()

def main(stdscr):
    global input_buffer, username
    curses.curs_set(1)
    proc = subprocess.Popen(
        ["./client"],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        text=True,
        bufsize=1
    )
    stdscr.clear()
    stdscr.addstr(5,5,"Enter Username: ")
    stdscr.refresh()

    curses.echo()
    username=stdscr.getstr(5,22,20).decode()
    curses.noecho()

    proc.stdin.write(username + "\n")
    proc.stdin.flush()

    threading.Thread(target=read_from_client,args=(proc,stdscr),daemon=True).start()

    try:
        while True:
            draw_ui(stdscr)

            try:
                ch = stdscr.getch()
            except KeyboardInterrupt:
                break

            if ch in [10, 13]:
                if input_buffer.strip():
                    proc.stdin.write(input_buffer + "\n")
                    proc.stdin.flush()
                    messages.append((username, input_buffer))
                    users.add(username)

                    input_buffer = ""

            elif ch in [127, curses.KEY_BACKSPACE]:
                input_buffer = input_buffer[:-1]

            elif ch == curses.KEY_UP or ch == curses.KEY_DOWN:
                continue   # ignore arrow keys

            elif 32 <= ch <= 126:
                input_buffer += chr(ch)


    finally:
        proc.terminate()
        curses.endwin()


if __name__ == "__main__":
    curses.wrapper(main)
