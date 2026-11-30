NAME     = webserv
CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -Iinclude -MMD -MP

SRC = src/http/httpRequest.cpp \
      src/http/httpResponse.cpp \
      src/main.cpp \
      src/config/ConfigLexer.cpp \
      src/config/ConfigParser.cpp \
      src/config/ConfigSyntaxParser.cpp \
      src/config/ConfigSyntaxParserServer.cpp \
      src/config/ConfigSyntaxParserLocation.cpp \
      src/config/ConfigSyntaxParserValidation.cpp \
      src/config/ListenEndpoint.cpp \
      src/config/Router.cpp \
      src/shared/ConfigTypes.cpp \
      src/shared/HttpTypes.cpp \
      src/shared/CgiTypes.cpp \
      src/shared/RequestOutcome.cpp \
      src/cgi/CgiManager.cpp \
      src/cgi/CgiHandler.cpp \
      src/cgi/CgiTaskBuilder.cpp \
      src/cgi/CgiResponseParser.cpp \
      src/core/Server.cpp \
      src/core/Client.cpp
      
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


.PHONY: http-check
http-check:
	@mkdir -p build
	$(CXX) -std=c++98 -Wall -Wextra -Werror -Iinclude \
	    src/http/main.cpp src/http/httpRequest.cpp src/http/httpResponse.cpp \
	    src/config/Router.cpp src/shared/*.cpp \
	    src/cgi/CgiTaskBuilder.cpp src/cgi/CgiResponseParser.cpp -o build/http-check
	@set -e; d=$$(mktemp -d); trap 'rm -rf "$$d"' EXIT; \
	    printf bonjour > "$$d/accueil.txt"; touch "$$d/test.py"; \
	    ./build/http-check "$$d"
