SRCDIR = src
INCDIR = include
OBJDIR = obj
BINDIR = bin
DOCDIR = doc

CC     ?= cc
FLEX   ?= flex
# Bison 3.6 ou plus. macOS fournit la version 2.3 : on cherche celle de Homebrew.
BISON  ?= $(firstword $(wildcard /opt/homebrew/opt/bison/bin/bison \
                                 /usr/local/opt/bison/bin/bison) bison)
PYTHON ?= python3
TEX     = pdflatex

CFLAGS ?= -g -O1
CPPFLAGS = -I$(INCDIR) -I$(OBJDIR) -I$(SRCDIR)
WARN    = -std=gnu11 -Wall -Wextra -Werror
# le code produit par flex n'est pas soumis à -Wextra -Werror
GENWARN = -std=gnu11 -Wall

MODULES = asa codegen semantic ts
OBJS    = $(MODULES:%=$(OBJDIR)/%.o) $(OBJDIR)/parser.o $(OBJDIR)/lexer.o
HEADERS = $(wildcard $(INCDIR)/*.h)

ARC    = $(BINDIR)/arc
RAMSIM = $(BINDIR)/ramsim

COVERAGE_MIN ?= 90
SAN = -fsanitize=address,undefined -fno-sanitize-recover=all

ifeq ($(shell uname -s),Darwin)
TIDY_FLAGS = -isysroot $(shell xcrun --show-sdk-path)
endif

all: $(ARC) $(RAMSIM)

$(OBJDIR) $(BINDIR):
	mkdir -p $@

$(ARC): $(OBJS) | $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@

$(RAMSIM): tools/ramsim.c | $(BINDIR)
	$(CC) $(WARN) $(CFLAGS) $< -o $@

$(OBJDIR)/parser.c: $(SRCDIR)/parser.y | $(OBJDIR)
	$(BISON) -Wall -Werror --defines=$(OBJDIR)/parser.h -o $@ $<

$(OBJDIR)/parser.h: $(OBJDIR)/parser.c

$(OBJDIR)/lexer.c: $(SRCDIR)/lexer.lex $(OBJDIR)/parser.h
	$(FLEX) -o $@ $<

$(OBJDIR)/parser.o $(OBJDIR)/lexer.o: $(OBJDIR)/%.o: $(OBJDIR)/%.c $(HEADERS)
	$(CC) $(GENWARN) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.c $(HEADERS) | $(OBJDIR)
	$(CC) $(WARN) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BINDIR)/test_modules: test/test_modules.c $(OBJDIR)/asa.o $(OBJDIR)/ts.o | $(BINDIR)
	$(CC) $(WARN) $(CPPFLAGS) $(CFLAGS) $^ -o $@

test: all $(BINDIR)/test_modules
	./$(BINDIR)/test_modules
	$(PYTHON) test/run_tests.py $(BINDIR)

# mêmes tests avec AddressSanitizer et UBSan
sanitize:
	$(MAKE) test OBJDIR=obj/san BINDIR=bin/san CFLAGS="-g -O1 $(SAN)"

# nécessite gcovr (pip install gcovr)
coverage:
	rm -rf obj/cov
	$(MAKE) test OBJDIR=obj/cov BINDIR=bin/cov CFLAGS="-g -O0 --coverage"
	gcovr --root . --filter 'src/' --filter 'tools/' --print-summary --txt \
		--gcov-ignore-errors=no_working_dir_found \
		--fail-under-line $(COVERAGE_MIN) obj/cov bin/cov

lint: $(OBJDIR)/parser.h
	clang-tidy --quiet $(MODULES:%=$(SRCDIR)/%.c) tools/ramsim.c -- -std=gnu11 $(CPPFLAGS) $(TIDY_FLAGS)

doc: $(DOCDIR)/arc_doc.pdf

$(DOCDIR)/arc_doc.pdf: $(DOCDIR)/arc_doc.tex
	$(TEX) -output-directory $(DOCDIR) $<

clean:
	rm -rf $(OBJDIR) $(BINDIR) a.ram

.PHONY: all test sanitize coverage lint doc clean
