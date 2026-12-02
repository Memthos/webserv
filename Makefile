CCXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -g

INCLUDES = includes/

VPATH = sources
SOURCES = main.cpp Manager.cpp Server.cpp Client.cpp Parser.cpp Exception.cpp CGI.cpp Signal.cpp utils.cpp \
			Request.cpp RequestAnswer.cpp RequestAutoindex.cpp RequestBodyParser.cpp RequestCgiExecution.cpp \
			RequestHeadersParser.cpp RequestMultipartParser.cpp Get.cpp Post.cpp Delete.cpp

OBJDIR = objs/
OBJS = $(addprefix $(OBJDIR), $(SOURCES:.cpp=.o))

NAME = webserv

all : $(NAME)

$(NAME) : $(OBJS)
	$(CCXX) $(CXXFLAGS) -o $@ $^

$(OBJDIR)%.o : %.cpp | $(OBJDIR)
	$(CCXX) $(CXXFLAGS) -o $@ -c $< -I $(INCLUDES)

$(OBJDIR) :
	mkdir -p $@

clean :
	rm -rf $(OBJDIR)

fclean : clean
	rm -f $(NAME)

re : fclean all

.PHONY : all clean fclean re
