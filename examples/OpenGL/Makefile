
ifdef CXX
	gcc := $(CXX)
else
	gcc := g++
endif

ifdef WASMTIMEAPI
  wasmtimeapi := $(WASMTIMEAPI)
else
  wasmtimeapi := ../../wasmtime
endif
libwasmtime := ../../wasmtime/lib/libwasmtime.a

ifdef GLFWLIB
  libglfw := $(GLFWLIB)/libglfw3.a
else
	libglfw := $(shell pkg-config --libs glfw3)
endif


options := -std=c++17  -fms-extensions \
             -g -O0
includes := -I$(wasmtimeapi)/include -I../../ -I../
link :=  $(libglfw) $(libwasmtime) 

# extras for non-linux platform build
optionsextra := -stdlib=libc++
includesextra := -I -Iglm -Iglfw/include -I../../libs/rive-renderer/include \
                 -I../../libs/rive-renderer/submodules/rive-cpp/include
linkextra := -framework Foundation -framework Cocoa -framework OpenGL -framework IOKit -framework CoreVideo

sources = demo.cpp ../../wander.cpp bmpread.c
objects = demo.o ../../wander.o bmpread.o

# Rule for compiling C files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@
target = opengl

# clang wants this on lnx
CXXFLAGS = $(includes) $(options)  

buildlinux: $(objects)
	$(gcc) $(objects) `pkg-config --libs glx` $(link) -o $(target) 

build:
	$(gcc) $(includes) $(includesextra) \
		$(options) $(optionsextra) \
		$(link) $(linkextra) -o $(target) $(sources)

clean: 
	rm -f $(target) $(objects)

run: build
	./opengl
