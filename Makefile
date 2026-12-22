# 班级考勤管理系统 - Makefile
# 环境：MinGW-w64 (GCC 13.2.0)
# 用法：mingw32-make         构建控制台版（默认，行为不变）
#       mingw32-make run     构建并运行控制台版
#       mingw32-make gui     构建 GUI 版
#       mingw32-make run-gui 构建并运行 GUI 版
#       mingw32-make clean   清理全部产物

CC      := gcc
CXX     := g++
CFLAGS  := -std=c99 -Wall -Wextra -Wno-unused-parameter -g
CXXFLAGS := -std=c++11 -Wall -Wextra -Wno-unknown-pragmas -Wno-unused-function -g

EASYX_INC     := lib/easyx/include
EASYX_LIB_DIR := lib/easyx/lib64
EASYX_LIBS    := -leasyx -lgdi32 -lole32 -lcomdlg32

CONSOLE_TARGET := attendance_system.exe
CONSOLE_SRCS   := utils.c student.c attendance.c stats.c storage.c auth.c ui.c signin.c main.c
CONSOLE_OBJS   := $(CONSOLE_SRCS:.c=.o)

GUI_TARGET   := attendance_gui.exe
GUI_C_SRCS   := $(CONSOLE_SRCS)
GUI_C_OBJS   := $(GUI_C_SRCS:.c=.gui.o)
GUI_CPP_SRCS := gui_app.cpp gui_page.cpp gui_widget.cpp
GUI_CPP_OBJS := $(GUI_CPP_SRCS:.cpp=.gui.o)
GUI_OBJS     := $(GUI_C_OBJS) $(GUI_CPP_OBJS)

HEADERS := attendance_system.h gui_app.h gui_page.h gui_widget.h gui_ui.h

.PHONY: all run gui run-gui rebuild clean clean-console clean-gui

all: $(CONSOLE_TARGET)

$(CONSOLE_TARGET): $(CONSOLE_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

gui: $(GUI_TARGET)

$(GUI_TARGET): $(GUI_OBJS)
	$(CXX) -mwindows -o $@ $^ -L$(EASYX_LIB_DIR) $(EASYX_LIBS)

%.gui.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -Wno-unused-function -DGUI_BUILD -c $< -o $@

%.gui.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -I$(EASYX_INC) -c $< -o $@

run: $(CONSOLE_TARGET)
	./$(CONSOLE_TARGET)

run-gui: $(GUI_TARGET)
	./$(GUI_TARGET)

clean-console:
	-del /Q $(subst /,\,$(CONSOLE_OBJS) $(CONSOLE_TARGET))

clean-gui:
	-del /Q $(subst /,\,$(GUI_OBJS) $(GUI_TARGET))

clean: clean-console clean-gui

rebuild: clean all gui
