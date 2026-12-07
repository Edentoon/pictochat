BUILDDIR := ..\build

CHATDIR = chat

TESTDIR := tests

USER_TEST_SRC := $(TESTDIR)\userTest.c chat\user.c
userTests := $(BUILDDIR)\userTests

SETUP_TEST_SRC := $(TESTDIR)\setupTest.c LAN\setup.c $(CHATDIR)\user.c
setupTests := $(BUILDDIR)\setupTests

MAIN_SRC := $(CHATDIR)\main.c LAN\setup.c $(CHATDIR)\user.c
main := $(BUILDDIR)\pictochat

all: $(chatTests) $(setupTests) $(main)

setuptest: $(setupTests)

usertest: $(userTests)

pictochat: $(main)

$(userTests): $(USER_TEST_SRC) | $(BUILDDIR)
	gcc $^ -o $@

$(setupTests): $(SETUP_TEST_SRC) | $(BUILDDIR)
	gcc $^ -o $@ -l ws2_32

$(main): $(MAIN_SRC) | $(BUILDDIR)
	gcc $^ -o $@ -l ws2_32

$(BUILDDIR):
	mkdir $(BUILDDIR)

