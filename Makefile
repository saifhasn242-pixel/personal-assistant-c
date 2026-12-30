CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -Iinclude
TARGET  = assistant
GUI_BIN = assistant_gui.exe
SRCS    = src/main.c src/common.c src/notes.c src/tasks.c
CORE    = src/common.c src/notes.c src/tasks.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all gui clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

gui: $(GUI_BIN)

$(GUI_BIN): src/gui_win32.c $(CORE)
	$(CC) $(CFLAGS) -o $@ $^ -mwindows -lcomctl32

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe $(GUI_BIN)
