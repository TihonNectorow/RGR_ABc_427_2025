# Makefile для проекта RGR

# Компилятор и флаги
CXX = g++
# -std=c++17 - стандарт языка
# -Wall -Wextra - показывать все основные и дополнительные предупреждения
# -fPIC - генерировать позиционно-независимый код, необходимо для .so
CXXFLAGS = -std=c++17 -Wall -Wextra -fPIC

# Флаги линковщика
# -ldl - подключить библиотеку для динамической загрузки (dlopen, dlsym)
LDFLAGS = -ldl

# Имя итогового исполняемого файла
TARGET = crypto_app

# Список всех динамических библиотек для сборки
LIBS = libaffine.so librabin.so libxtea.so

# Основная цель: собирает исполняемый файл и все библиотеки
# Это цель по умолчанию, которая выполнится при запуске `make` без аргументов.
all: $(TARGET) $(LIBS)

# Правило для сборки основного исполняемого файла
$(TARGET): main.o
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.o $(LDFLAGS)

# Правило для компиляции main.cpp в объектный файл main.o
# Зависит от header.h, поэтому будет пересобран при его изменении.
main.o: main.cpp header.h
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

# --- Правила для сборки динамических библиотек ---

# -shared - указывает компилятору создать динамическую библиотеку
# $@ - автоматическая переменная, означающая имя цели (например, libaffine.so)
# $< - автоматическая переменная, означающая имя первой зависимости (например, affine.cpp)

libaffine.so: affine.cpp header.h
	$(CXX) $(CXXFLAGS) -shared -o $@ $<

librabin.so: rabin.cpp header.h
	$(CXX) $(CXXFLAGS) -shared -o $@ $<

libxtea.so: xtea.cpp header.h
	$(CXX) $(CXXFLAGS) -shared -o $@ $<


# --- Вспомогательные цели ---

# Цель для запуска приложения после сборки
run: all
	./$(TARGET)

# Цель для очистки всех сгенерированных файлов
clean:
	rm -f $(TARGET) main.o $(LIBS)

# Объявление "фальшивых" целей, которые не являются файлами
.PHONY: all clean run
