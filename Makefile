NAME     = webserv
CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -Iinclude -MMD -MP

SRC = src/main.cpp \
      src/config/ConfigParser.cpp \
      src/config/Router.cpp \
      src/cgi/CgiManager.cpp \
      src/core/Server.cpp \
      src/core/EventLoop.cpp \
      src/core/ClientConnection.cpp 
      #src/http/HttpParser.cpp \
      #src/http/HttpResponse.cpp \
      #src/http/HttpHandler.cpp \
      #src/http/FileService.cpp

OBJ = $(SRC:src/%.cpp=build/%.o)
DEP = $(OBJ:.o=.d)

all: $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) -o $(NAME)

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf build

fclean: clean
	rm -f $(NAME)

re: fclean all

-include $(DEP)
.PHONY: all clean fclean re
