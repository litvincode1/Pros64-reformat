# Nuke built-in rules.
.SUFFIXES:

# This is the name that our final executable will have.
override OUTPUT := myos

# User controllable toolchain and toolchain prefix.
TOOLCHAIN :=
TOOLCHAIN_PREFIX :=
ifneq ($(TOOLCHAIN),)
    ifeq ($(TOOLCHAIN_PREFIX),)
        TOOLCHAIN_PREFIX := $(TOOLCHAIN)-
    endif
endif

# --- ИЗМЕНЕНИЕ: Настройка компиляторов ---
ifneq ($(TOOLCHAIN_PREFIX),)
    CC  := $(TOOLCHAIN_PREFIX)gcc
    CXX := $(TOOLCHAIN_PREFIX)g++
else
    CC  := cc
    CXX := c++
endif

LD := $(TOOLCHAIN_PREFIX)ld

ifeq ($(TOOLCHAIN),llvm)
    CC  := clang
    CXX := clang++
    LD  := ld.lld
endif

# User controllable flags.
CFLAGS   := -Wall -Wextra -Werror -std=gnu11 -g -pipe -I src/libc/include/ -I src/boot/
CXXFLAGS := -Wall -Wextra -Werror -std=gnu++20 -g -pipe -I src/libc/include/ -I src/boot/
CPPFLAGS :=
NASMFLAGS := -g
LDFLAGS  :=

# Check if CC is Clang.
override CC_IS_CLANG := $(shell ! $(CC) --version 2>/dev/null | grep -q '^Target: '; echo $$?)

ifeq ($(CC_IS_CLANG),1)
    override CC  += -target x86_64-unknown-none-elf
    override CXX += -target x86_64-unknown-none-elf
endif

# Internal C flags.
override CFLAGS += \
    -Wall -Wextra -std=gnu11 \
    -ffreestanding -fno-stack-protector -fno-stack-check \
    -fno-lto -fno-PIC -m64 -march=x86-64 -mabi=sysv \
    -mno-80387 -mno-mmx -mno-sse -mno-sse2 -mno-red-zone -mcmodel=kernel \
    -ffunction-sections -fdata-sections

# --- ИЗМЕНЕНИЕ: Флаги для C++ (без исключений и RTTI) ---
override CXXFLAGS += \
    -Wall -Wextra -std=gnu++17 \
    -ffreestanding -fno-stack-protector -fno-stack-check \
    -fno-lto -fno-PIC -m64 -march=x86-64 -mabi=sysv \
    -mno-80387 -mno-mmx -mno-sse -mno-sse2 -mno-red-zone -mcmodel=kernel \
    -ffunction-sections -fdata-sections \
    -fno-exceptions -fno-rtti -fno-use-cxa-atexit

override CPPFLAGS := \
    -I src \
    $(CPPFLAGS) \
    -MMD -MP

override NASMFLAGS := -f elf64 $(patsubst -g,-g -F dwarf,$(NASMFLAGS)) -Wall

override LDFLAGS += \
    -m elf_x86_64 -nostdlib -static \
    -z max-page-size=0x1000 --gc-sections -T linker.lds

# --- ИЗМЕНЕНИЕ: Поиск файлов C++ (*.cpp) ---
override SRCFILES := $(shell find -L src -type f 2>/dev/null | LC_ALL=C sort)
override CFILES    := $(filter %.c,$(SRCFILES))
override CPPFILES  := $(filter %.cpp,$(SRCFILES))
override ASFILES   := $(filter %.S,$(SRCFILES))
override NASMFILES := $(filter %.asm,$(SRCFILES))

# Объединяем все объекты
override OBJ := $(addprefix obj/,$(CFILES:.c=.c.o) $(CPPFILES:.cpp=.cpp.o) $(ASFILES:.S=.S.o) $(NASMFILES:.asm=.asm.o))
override HEADER_DEPS := $(addprefix obj/,$(CFILES:.c=.c.d) $(CPPFILES:.cpp=.cpp.d) $(ASFILES:.S=.S.d))

.PHONY: all
all: bin/$(OUTPUT)

-include $(HEADER_DEPS)

bin/$(OUTPUT): GNUmakefile linker.lds $(OBJ)
	mkdir -p "$(dir $@)"
	$(LD) $(LDFLAGS) $(OBJ) -o $@

# Rules for C
obj/%.c.o: %.c GNUmakefile
	mkdir -p "$(dir $@)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

# --- ИЗМЕНЕНИЕ: Правило для C++ ---
obj/%.cpp.o: %.cpp GNUmakefile
	mkdir -p "$(dir $@)"
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

# Rules for S
obj/%.S.o: %.S GNUmakefile
	mkdir -p "$(dir $@)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

# Rules for nasm
obj/%.asm.o: %.asm GNUmakefile
	mkdir -p "$(dir $@)"
	nasm $(NASMFLAGS) $< -o $@

.PHONY: clean
clean:
	rm -rf bin obj