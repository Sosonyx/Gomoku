NAME =  Gomoku

SRC =  	main.cpp  \
		board/Move.cpp  \
		board/Board.cpp  \
		board/BoardDebug.cpp  \
		board/BoardEval.cpp  \
		game/Game.cpp	\
		render/Render.cpp	\
		MinMax.cpp\
		MinMax/MinMax.cpp\
# 		analysis/LineView.cpp	\
# 		analysis/SideView.cpp	\

D_SRC = src/

D_BUILD = .build/
OBJ =  	$(addprefix $(D_BUILD), $(SRC:.cpp=.o))

CPP =  c++
FLAGS = -Wall -Wextra -Werror -std=c++23 -MMD
# OFLAGS =  -O3 -march=native -g
OFLAGS =  -O3 -march=native   -pg
INC = inc/
SDL_LIBS = sdl2 SDL2_ttf SDL2_image
IFLAGS =  $(addprefix -I, $(INC)) $(shell pkg-config --cflags $(SDL_LIBS))
LIB_FLAGS = $(shell pkg-config --libs $(SDL_LIBS)) $(shell pkg-config --libs SDL2_gfx 2>/dev/null || echo -lSDL2_gfx)

RM =  rm -rf

MAKE += --no-print-directory

all:	$(NAME)

$(NAME):	 $(OBJ)
	$(CPP) $(OFLAGS) -o$@ $(OBJ) $(LIB_FLAGS)

$(OBJ): $(D_BUILD)%.o:	$(D_SRC)%.cpp
	@mkdir -p $(@D)
	$(CPP) $(FLAGS) $(OFLAGS) $(IFLAGS) -c $< -o $@

gprof:	$(NAME)
	gprof ./$(NAME) >gprof.out
	

clean:
	@$(RM) $(D_BUILD)

fclean: clean
	@$(RM) $(NAME)

re: fclean
	@$(MAKE) all

DEPS = $(addprefix $(D_BUILD), $(SRC:.cpp=.d))
-include $(DEPS)

.PHONY: re fclean clean all
