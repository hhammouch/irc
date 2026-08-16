NAME = ircserv
CC = c++
#FLAGS = -Wall -Wextra -Werror -std=c++98 -Iheaders

SRC = main.cpp src/server.cpp src/client.cpp src/channel.cpp src/commands.cpp pars/parser.cpp pars/command.cpp 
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

