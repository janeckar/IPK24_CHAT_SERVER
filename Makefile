# author: Radek Janečka
# email: xjanec34@stud.fit.vutbr.cz
# date: 27. 3. 2024

CC=g++
CFLAGS = -I$(IDIR) -std=c++2a -Wall -pedantic # -Wextra -Werror
MKDIR_Guard = @mkdir -p $(@D)

# basic directory structure
IDIR=include
SDIR=src
ODIR=obj

DEPS = $(wildcard $(IDIR)/*.h) $(wildcard $(IDIR)/*/*.h)
SRC = $(wildcard $(SDIR)/*.cpp) $(wildcard $(SDIR)/*/*.cpp)
OBJ = $(patsubst $(SDIR)/%.cpp, $(ODIR)/%.o, $(SRC))
OBJ_CLIENT = $(filter-out $(ODIR)/ipk24chat-server.o, $(OBJ))
OBJ_DEMO_SERVER = $(filter-out $(ODIR)/ipk24chat-client.o, $(OBJ))

all: ipk24chat-server ipk24chat-client

$(ODIR)/%.o: $(SDIR)/%.cpp $(DEPS)
	$(MKDIR_Guard)
	$(CC) -c -o $@ $< $(CFLAGS)

ipk24chat-client: $(OBJ_CLIENT)
	$(CC) -o $@ $^ $(CFLAGS)

ipk24chat-server: $(OBJ_DEMO_SERVER)
	$(CC) -o $@ $^ $(CFLAGS)

.PHONY: clean

archive:
	zip -r xjanec34.zip LICENSE Makefile README.md CHANGELOG.md src/ include/ test/ img/

doxygen:
	doxygen Doxyfile

clean:
	rm -f $(ODIR)/*.o
	rm -f $(ODIR)/*/*.o
	rm -f ipk24chat-client
	rm -f ipk24chat-demo-server
