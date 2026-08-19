#!/usr/bin/env python3
import socket
import datetime
import time

SERVER = "127.0.0.1"
PORT = 6667
PASSWORD = "pass"
NICK = "bot"
CHANNEL = "#general"

def main():
    # create a network socket (IPv4, TCP)
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    
    try:
        print(f"Connecting to {SERVER}:{PORT}...")
        s.connect((SERVER, PORT))
        s.send(f"PASS {PASSWORD}\r\n".encode("utf-8"))
        s.send(f"NICK {NICK}\r\n".encode("utf-8"))
        s.send(f"USER {NICK} 0 * :I am a helpful bot\r\n".encode("utf-8"))
        time.sleep(1)
        s.send(f"JOIN {CHANNEL}\r\n".encode("utf-8"))
        print(f"Bot connected and joined {CHANNEL}!")

        while True:
            # Read up to 2048 bytes of data from the server
            data = s.recv(2048).decode("utf-8")
            if not data:
                print("Connection closed by server.")
                break
            print(data.strip())

            lines = data.split('\r\n')
            for line in lines:
                if not line:
                    continue
                if "PRIVMSG" in line:
                    parts = line.split()
                    if len(parts) >= 3:
                        sender_nick = parts[0].split('!')[0][1:] # gets "hamza"
                        target = parts[2] # gets "#general" or "bot"
                        
                        reply_to = sender_nick if target == NICK else target

                        if ":!joke" in line:
                            reply = "Why do programmers prefer dark mode? Because light attracts bugs!"
                            s.send(f"PRIVMSG {reply_to} :{reply}\r\n".encode("utf-8"))
                        
                        elif ":!hello" in line:
                            reply = f"Hello there, {sender_nick}!"
                            s.send(f"PRIVMSG {reply_to} :{reply}\r\n".encode("utf-8"))
                            
                        elif ":!time" in line:
                            now = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                            reply = f"The current server time is: {now}"
                            s.send(f"PRIVMSG {reply_to} :{reply}\r\n".encode("utf-8"))

    except KeyboardInterrupt:
        print("\nBot shutting down gracefully (Ctrl+C pressed).")
    except Exception as e:
        print(f"An error occurred: {e}")
    finally:
        # close the socket
        s.close()

if __name__ == "__main__":
    main()
