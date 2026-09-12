#!/usr/bin/env python3
import argparse
import os
import sys
import socket
import datetime
import time

SERVER = "127.0.0.1"
PORT = 6667
PASSWORD = os.environ.get("IRC_PASSWORD", "pass")
NICK = "bot"
CHANNEL = "#general"

def irc_lower(value):
    return value.lower().translate(str.maketrans('[]\\^', '{}|~'))

def main():
    # create a network socket (IPv4, TCP)
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    
    try:
        print(f"Connecting to {SERVER}:{PORT}...")
        s.settimeout(10)
        s.connect((SERVER, PORT))
        s.settimeout(None)
        s.sendall(f"PASS {PASSWORD}\r\n".encode("utf-8"))
        s.sendall(f"NICK {NICK}\r\n".encode("utf-8"))
        s.sendall(f"USER {NICK} 0 * :I am a helpful bot\r\n".encode("utf-8"))
        buffer = b''
        last_reply = 0.0
        joined = False

        while True:
            # Read up to 2048 bytes of data from the server
            data = s.recv(2048)
            if not data:
                print("Connection closed by server.")
                break
            buffer += data
            if len(buffer) > 8192:
                raise RuntimeError("Oversized input from server")
            lines = buffer.split(b'\n')
            buffer = lines.pop() # keep incomplete TCP fragments for the next recv
            for line in lines:
                line = line.rstrip(b'\r').decode("utf-8", errors="replace")
                if not line:
                    continue
                print(line)
                parts = line.split(' ', 3)
                command = parts[1] if parts[0].startswith(':') and len(parts) > 1 else parts[0]
                if command == "PING":
                    token = line.split("PING ", 1)[1] if "PING " in line else ":ircserv"
                    s.sendall(f"PONG {token}\r\n".encode("utf-8"))
                elif command == "001" and not joined:
                    s.sendall(f"JOIN {CHANNEL}\r\n".encode("utf-8"))
                    joined = True
                elif command in ("403", "405", "431", "432", "433", "461", "464", "471", "473", "475", "ERROR"):
                    raise RuntimeError(line)
                elif command == "KICK" and len(parts) == 4 and irc_lower(parts[3].split()[0]) == irc_lower(NICK):
                    raise RuntimeError("Bot was kicked")
                if command == "PRIVMSG":
                    if len(parts) == 4 and parts[3].startswith(':'):
                        sender_nick = parts[0].split('!')[0][1:] # gets "hamza"
                        target = parts[2] # gets "#general" or "bot"
                        
                        if not sender_nick or irc_lower(sender_nick) == irc_lower(NICK):
                            continue
                        text = parts[3][1:].strip()
                        if text not in ("!joke", "!hello", "!time", "!help"):
                            continue
                        now = time.monotonic()
                        if now - last_reply < 0.5:
                            continue
                        last_reply = now
                        reply_to = sender_nick if irc_lower(target) == irc_lower(NICK) else target

                        if text == "!joke":
                            reply = "Why do programmers prefer dark mode? Because light attracts bugs!"
                            s.sendall(f"PRIVMSG {reply_to} :{reply}\r\n".encode("utf-8"))
                        
                        elif text == "!hello":
                            reply = f"Hello there, {sender_nick}!"
                            s.sendall(f"PRIVMSG {reply_to} :{reply}\r\n".encode("utf-8"))
                            
                        elif text == "!time":
                            now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                            reply = f"The current server time is: {now}"
                            s.sendall(f"PRIVMSG {reply_to} :{reply}\r\n".encode("utf-8"))

                        elif text == "!help":
                            reply = "Commands: !hello, !joke, !time, !help"
                            s.sendall(f"PRIVMSG {reply_to} :{reply}\r\n".encode("utf-8"))

    except KeyboardInterrupt:
        print("\nBot shutting down gracefully (Ctrl+C pressed).")
    except Exception as e:
        print(f"An error occurred: {e}", file=sys.stderr)
        return 1
    finally:
        # close the socket
        s.close()

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Optional ft_irc helper bot")
    parser.add_argument('--host', default=SERVER)
    parser.add_argument('--port', type=int, default=PORT)
    parser.add_argument('--password', default=PASSWORD)
    parser.add_argument('--nick', default=NICK)
    parser.add_argument('--channel', default=CHANNEL)
    args = parser.parse_args()
    if not 1 <= args.port <= 65535:
        parser.error("port must be between 1 and 65535")
    for value in (args.password, args.nick, args.channel):
        if not value or any(ord(char) <= 32 or ord(char) == 127 for char in value):
            parser.error("password, nick and channel must be nonempty IRC tokens")
    SERVER, PORT, PASSWORD, NICK, CHANNEL = args.host, args.port, args.password, args.nick, args.channel
    sys.exit(main())
