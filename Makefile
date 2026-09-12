NAME = ircserv
CC = c++
FLAGS = -Wall -Wextra -Werror -std=c++98

SRC = main.cpp src/server.cpp src/client.cpp src/channel.cpp src/commands.cpp \
	  src/utils.cpp src/chan_join.cpp src/chan_msg.cpp src/chan_op.cpp src/chan_mode.cpp \
	  pars/parser.cpp pars/parsed_cmds.cpp src/queries.cpp
OBJ = $(SRC:.cpp=.o)
DEP = $(OBJ:.o=.d)

all: $(NAME)

$(NAME): $(OBJ)
	$(CC) $(FLAGS) $(OBJ) -o $(NAME)

%.o: %.cpp Makefile
	$(CC) $(FLAGS) -c $< -o $@


clean:
	rm -f $(OBJ) $(DEP)

fclean: clean
	rm -f $(NAME)

re:
	$(MAKE) fclean
	$(MAKE) all


.PHONY: all clean fclean re
