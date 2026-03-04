CFLAGS=-g
LIBS=~cpen212/Public/lab3/lib/lib212alloc.a -lm

%.o: %.c myalloc.h mycommon.h
	$(CC) $(CFLAGS) -c -o $@ $<

myalloc: myalloc.o mydebug.o
	$(CC) $(LDFLAGS) -o $@ $^ $(LIBS)

.PHONY: clean
clean:
	$(RM) *.o myalloc
