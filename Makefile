NAME = ircserv
CC = c++
FLAGS = -Wall -Wextra -Werror -std=c++98 -fsanitize=address

SRC = main.cpp src/server.cpp src/client.cpp src/channel.cpp src/commands.cpp \
	  src/utils.cpp src/chan_join.cpp src/chan_msg.cpp src/chan_op.cpp src/chan_mode.cpp \
	  pars/parser.cpp pars/parsed_cmds.cpp
OBJ = $(SRC:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(FLAGS) $(OBJ) -o $(NAME)

%.o: %.cpp
	$(CC) $(FLAGS) -c $< -o $@


clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

