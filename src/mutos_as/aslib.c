/*
 * aslib.c - the machine and the library around the original as: the
 * memory image (as.h) and its initial state, crt0's argument words, the
 * small stack area, sbrk(), the system calls, and the libc the binary was
 * linked with - an older one than the tree's libc.a, read from the binary
 * (tests/realbin/asmap.txt): v7's stdio with a malloc()'d buffer for every
 * FILE but stdout (_sobuf) and stderr (unbuffered), _filbuf(), _flsbuf(),
 * fflush(), fclose(), fopen() (_findiop(), _endopen()), fseek(), rewind(),
 * getw(), putw(), fwrite(), fgets(), fputs(), fprintf() through _doprnt(),
 * exit()'s _cleanup(), v7's malloc() and free(), mktemp(), strcmp(),
 * strcpy(), strncpy(), strlen(), atof() - each on the image -, and the
 * refusals (astrap()).
 */
#define _POSIX_C_SOURCE 200809L

#include "as.h"
#include "fltconst.h"
#include "asrules/asrules.h"
#include "v30/v30.h"
#include "../h/mutos_root.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

uint8_t	am[65536];
uint8_t	aa[65536];

/* the argument strings: crt0 finds them at the top of the data segment,
   as the emulator puts them (tests/realbin/mutosemu.py); the 16 bytes
   above are zero there */
#define	F_ARGTOP	0xfff0
#define	AS_ARGMIN	0x9000	/* they must leave the original room */
/* the stack below the argument words: the original's frames, not
   modelled but for the few the port keeps (as_push()), which the heap
   must not reach */
#define	AS_STACK	0x0800
#define	AS_FRAMES	0x0100	/* the port's frames' area */
#define	AS_RO		0x0300	/* the port's own data, below its frames */

static	uint16_t heap_limit;	/* the break may not pass it */
static	uint16_t sp0;		/* the original's stack pointer at the start:
				   crt0's argument words */
static	uint16_t frame_top;	/* the port's frames grow down from it */
static	uint16_t frame_sp;
static	uint16_t frame_lo;

/* ---- the image ----------------------------------------------------- */

static void
attr(uint16_t lo, uint32_t hi, uint8_t a)
{
	uint32_t i;

	for (i = lo; i < hi; i++)
		aa[i] = a;
}

/*
 * The image at the start: the binary's initialized data at address 0, the
 * BSS zero, then crt0's work - the argument strings at the top of the data
 * segment and below them the words main() is called with (argc, argv[],
 * 0, an empty environment, 0), laid out as tests/realbin/mutosemu.py lays
 * them out (argv[0] is "as"), environ pointing at the empty environment;
 * crt0 stores the code segment into the far pointers' segment words 4
 * and 8 - under the emulator 0x1000. The whole data segment and BSS are
 * modelled, and the 16 zero bytes above the argument strings (main()
 * reads the byte before a name it takes for the input's, at 0xffff when
 * there is none); not modelled: the stack, but for the argument strings
 * and words and the port's frames.
 */
void
as_init(int argc, char **argv, uint16_t *mutos_argv)
{
	uint16_t top = F_ARGTOP, words, pad;
	uint16_t *ptrs;
	int i;

	memset(am, 0, sizeof(am));
	memset(aa, A_NONE, sizeof(aa));
	memcpy(am, as_data, AS_DSIZE);
	am[4] = 0x00;
	am[5] = 0x10;
	am[8] = 0x00;
	am[9] = 0x10;
	attr(0x0000, AS_END, A_MEM);		/* crt0's words, the data, the
						   BSS */
	attr(F_ARGTOP, 0x10000, A_MEM);		/* the zeros above */

	if (argc < 1 || argc > 4000)
		astrap("an argument count the image cannot hold");
	ptrs = malloc(sizeof(*ptrs) * (size_t)argc);
	if (ptrs == NULL)
		astrap("no memory for the argument list");
	for (i = 0; i < argc; i++) {
		const char *a = i == 0 ? "as" : argv[i];
		size_t n = strlen(a) + 1;
		size_t k;

		if ((size_t)(top - AS_ARGMIN) < n + 2 * (size_t)(argc + 3))
			astrap("arguments longer than the image's argument area");
		top = (uint16_t)(top - n);
		for (k = 0; k < n; k++) {
			aa[top + k] = A_MEM;
			am[top + k] = (uint8_t)a[k];
		}
		ptrs[i] = top;
	}
	pad = top;
	top &= (uint16_t)~1;
	if (pad != top) {			/* the byte between: 0 */
		aa[top] = A_MEM;
		am[top] = 0;
	}
	words = (uint16_t)(top - 2 * (argc + 3));
	attr(words, top, A_MEM);
	ww(words, (uint16_t)argc);
	for (i = 0; i < argc; i++)
		ww((uint16_t)(words + 2 + 2 * i), ptrs[i]);
	ww((uint16_t)(words + 2 + 2 * argc), 0);	/* argv's end */
	ww((uint16_t)(words + 4 + 2 * argc), 0);	/* no environment */
	ww(ENVIRON, (uint16_t)(words + 4 + 2 * argc));
	free(ptrs);
	*mutos_argv = (uint16_t)(words + 2);
	sp0 = words;

	/* the port's frames below the words */
	frame_top = (uint16_t)((words - 0x40) & ~1);
	frame_lo = (uint16_t)(frame_top - AS_FRAMES);
	frame_sp = frame_top;
	heap_limit = (uint16_t)(words - AS_STACK);
	/* between the break and the port's own data below its frames the
	   segment is memory the original never writes: zero, as under the
	   emulator, which maps the whole segment - a wild pointer reads zeros
	   there and its writes stay (a symbol hashed below the hash table,
	   AS-15). The original's stack goes 0x2b6 bytes below the argument
	   words at most (the overflow message of AS-03 through the signal;
	   measured under the emulator, the segment below them filled with a
	   pattern, on every golden source with and without -gCl, every case of
	   tests/realbin/ascmp.py and the fuzzers' cases - only runs that crash
	   go further); the port's frames and data end 0x440 below them. */
	attr(AS_END, (uint16_t)(frame_lo - AS_RO), A_MEM);
}

/*
 * The port's own read-only data in the image (-1's word table and its
 * messages, v30/v30.c): below the port's frames, in the stack area
 * the original's frames would use, which the image does not model.
 */
static	uint16_t ro_next;

uint16_t
as_ro(const void *p, uint16_t n)
{
	uint16_t a;

	if (ro_next == 0)
		ro_next = (uint16_t)(frame_lo - AS_RO);
	if ((uint16_t)(frame_lo - ro_next) < n)
		astrap("the port's own data past its area");
	a = ro_next;
	memcpy(am + a, p, n);
	attr(a, (uint32_t)a + n, A_RO);
	ro_next = (uint16_t)((a + n + 1) & ~1);
	return a;
}

uint16_t
as_push(uint16_t n)
{
	n = (uint16_t)((n + 1) & ~1);
	if ((uint16_t)(frame_sp - frame_lo) < n)
		astrap("the port's frames past their area");
	frame_sp = (uint16_t)(frame_sp - n);
	attr(frame_sp, (uint32_t)frame_sp + n, A_MEM);
	memset(am + frame_sp, 0, n);
	return frame_sp;
}

void
as_pop(uint16_t n)
{
	n = (uint16_t)((n + 1) & ~1);
	attr(frame_sp, (uint32_t)frame_sp + n, A_NONE);
	frame_sp = (uint16_t)(frame_sp + n);
}

/* ---- the refusals ---------------------------------------------------- */

static void
host_write(int fd, const uint8_t *b, size_t n)
{
	while (n > 0) {
		ssize_t w = write(fd, b, n);

		if (w < 0) {
			if (errno == EINTR)
				continue;
			return;		/* the original ignores write errors */
		}
		b += w;
		n -= (size_t)w;
	}
}

static char tmphost[4096];	/* the intermediate file, on the host */

/*
 * A refusal: what the original would have written by then is in the
 * files (the blocks stdio wrote); the message goes to stderr, the status
 * is 2. The intermediate file is removed.
 */
void
astrap(const char *what)
{
	char m[400];
	int n;

	n = snprintf(m, sizeof(m), "as: %s - the original depends on state "
	    "the port does not model here; refused\n", what);
	if (n > 0)
		host_write(2, (const uint8_t *)m, (size_t)n < sizeof(m) ? (size_t)n
		    : sizeof(m) - 1);
	if (tmphost[0])
		unlink(tmphost);
	exit(2);
}

void
astrap_at(uint16_t a, int write)
{
	char what[200];
	const char *where;

	(void)a;
	where = "the stack (the original's frames)";
	snprintf(what, sizeof(what), "a %s %04x, %s",
	    write ? "write to" : "read of", a, where);
	astrap(what);
}

/*
 * Every system call goes through crt0's far pointer at word 6 and word 8
 * (the code segment). as never writes them (nothing of its runs below
 * address 10); a changed one is refused.
 */
static void
check_farptr(void)
{
	if (rw(6) != 2 || rw(8) != 0x1000)
		astrap("a system call through crt0's far pointer, written over");
}

/* ---- sbrk() ------------------------------------------------------------ */

/*
 * The binary's sbrk (text 662e): 0 gives the break; a break past 64K is
 * ENOMEM (-1); else break() - which the emulator always grants, and
 * MUTOS's kernel refuses somewhere below the stack, at a limit not known:
 * a break that would come near the stack is refused here.
 */
static int16_t
c_sbrk(int16_t n)
{
	uint16_t old = rw(CURBRK);
	uint32_t nu = (uint32_t)old + (uint16_t)n;

	if (n == 0)
		return (int16_t)old;
	if (nu > 0xffff) {
		ww(ERRNO, 12);			/* ENOMEM */
		return -1;
	}
	check_farptr();
	if (nu > heap_limit)
		astrap("a heap that reaches the stack (MUTOS's own break limit "
		    "is not known)");
	ww(CURBRK, (uint16_t)nu);
	return (int16_t)old;
}

/* ---- malloc() and free() (text 57b8, 58c4, 58de) --------------------- */

/*
 * v7's malloc on 2-byte words, as the binary has it: a block is a word
 * pointing to the next block, its low bit set when busy; allocp the
 * search pointer, the arena's start word at ALLOCT (allocs, 7402, at
 * first). The arena grows by sbrk() in blocks of 1K (temp words rounded
 * to 512), addblock() (58de) linking a new piece in.
 */
static void
addblock(uint16_t p, uint16_t n)
{
	uint16_t q, last, r;

	last = (uint16_t)(p + ((n >> 1) << 1) - 2);
	ww(p, last);
	if (rw(ALLOCS) == 0)
		ww(ALLOCS, ALLOCS);
	q = rw(ALLOCT);
	for (;;) {
		r = (uint16_t)(rw(q) & ~1);
		if (r == rw(ALLOCT))
			break;
		if (r > last && q < p)
			break;
		q = r;
	}
	ww(q, (uint16_t)(q + 2 == p ? p : (p | 1)));
	ww(last, (uint16_t)(last + 2 == r ? r : (r | 1)));
	if (rw(ALLOCT) > p)
		ww(ALLOCT, p);
}

uint16_t
c_malloc(uint16_t nbytes)
{
	uint16_t nw = (uint16_t)((uint16_t)(nbytes + 3) >> 1);
	uint16_t p, q;
	int16_t s;

	for (;;) {
		p = rw(ALLOCP);
		if (rw(ALLOCS) != 0) {
			ww(MTEMP, 0);
			for (;;) {
				if (!(rw(p) & 1)) {
					while (!(rw(q = rw(p)) & 1))
						ww(p, rw(q));
					if ((uint16_t)(p + 2 * nw) <= q
					    && (uint16_t)(p + 2 * nw) >= p)
						goto found;
				}
				q = p;
				p = (uint16_t)(rw(p) & ~1);
				if (p > q)
					continue;
				if (p != rw(ALLOCT))
					return 0;
				INCW(MTEMP);
				if (RI(MTEMP) > 1)
					break;
			}
		}
		/* grow (582e) */
		ww(MTEMP, (uint16_t)(((int16_t)(nw + 0x200) / 0x200) << 9));
		q = (uint16_t)c_sbrk(0);
		if ((uint16_t)(q + 2 * rw(MTEMP)) <= q)
			return 0;
		for (;;) {
			s = c_sbrk((int16_t)(2 * rw(MTEMP)));
			if (s != -1)
				break;
			ww(MTEMP, (uint16_t)(rw(MTEMP) - 16));
			if (RI(MTEMP) <= (int16_t)nw)
				return 0;
		}
		addblock((uint16_t)s, (uint16_t)(2 * rw(MTEMP)));
		ww(ALLOCP, rw(ALLOCT));
	}
found:
	{
		uint16_t b = (uint16_t)(p + 2 * nw);

		ww(ALLOCP, b);
		if (q > b) {
			ww(ALLOCX, rw(b));
			ww(b, rw(p));
		}
		ww(p, (uint16_t)(b | 1));
		return (uint16_t)(p + 2);
	}
}

static void
c_free(uint16_t ap)
{
	uint16_t p = (uint16_t)(ap - 2);

	ww(ALLOCP, p);
	ww(p, (uint16_t)(rw(p) & ~1));
}

/* ---- the system calls ------------------------------------------------- */

#define	NFD	20		/* v7's NOFILE */
static	int	hostfd[NFD] = {0, 1, 2, -1, -1, -1, -1, -1, -1, -1,
			       -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

static void
set_errno(int e)
{
	ww(ERRNO, (uint16_t)(e > 0 && e <= 34 ? e : 22));
}

/*
 * A file name of the image: a name of the command line is the host's; an
 * absolute one the original has compiled in (/tmp/AS...) or reads from the
 * source (.insrt "/usr/...") is a name of the MUTOS file system, looked up
 * under the MUTOS root (src/h/mutos_root.h; docs/TOOLCHAIN_PLAN.md,
 * decision 2: names from the command line are host paths). The argument
 * strings are
 * the only names from the command line: they are in the argument area,
 * above the port's frames.
 */
static void
host_name(uint16_t name, char *buf, size_t n)
{
	char nm[4096];
	size_t k = 0;
	uint16_t a = name;

	while (rb(a) != 0) {
		if (k + 1 >= sizeof(nm))
			astrap("a file name longer than the host takes");
		nm[k++] = (char)UB(a);
		a++;
	}
	nm[k] = '\0';
	if (nm[0] == '/' && name < frame_top) {
		if (mutos_path(buf, n, nm) == NULL)
			astrap("a MUTOS path longer than the host takes");
	} else {
		if (k + 1 > n)
			astrap("a file name longer than the host takes");
		memcpy(buf, nm, k + 1);
	}
}

static int16_t
newfd(int h)
{
	int fd;

	for (fd = 0; fd < NFD; fd++)
		if (hostfd[fd] < 0) {
			hostfd[fd] = h;
			return (int16_t)fd;
		}
	close(h);
	set_errno(24);				/* EMFILE */
	return -1;
}

static int16_t
sys_open(uint16_t name, int16_t mode)
{
	char path[4096];
	struct stat st;
	int h;

	check_farptr();
	host_name(name, path, sizeof(path));
	if ((uint16_t)mode > 2) {
		set_errno(EINVAL);
		return -1;
	}
	h = open(path, mode == 0 ? O_RDONLY : mode == 1 ? O_WRONLY : O_RDWR);
	if (h < 0) {
		set_errno(errno);
		return -1;
	}
	if (fstat(h, &st) == 0 && S_ISDIR(st.st_mode)) {
		/* the emulator does not open a directory */
		close(h);
		set_errno(21);			/* EISDIR */
		return -1;
	}
	return newfd(h);
}

static int16_t
sys_creat(uint16_t name, int16_t mode)
{
	char path[4096];
	int h;

	check_farptr();
	host_name(name, path, sizeof(path));
	h = open(path, O_WRONLY | O_CREAT | O_TRUNC, (mode_t)(mode & 07777));
	if (h < 0) {
		set_errno(errno);
		return -1;
	}
	return newfd(h);
}

static int16_t
sys_close(int16_t fd)
{
	check_farptr();
	if (fd < 0 || fd >= NFD || hostfd[fd] < 0) {
		set_errno(EBADF);
		return -1;
	}
	if (hostfd[fd] > 2)
		close(hostfd[fd]);
	hostfd[fd] = -1;
	return 0;
}

/* read(fd, buf, n): as much as there is up to n, into the image */
static int16_t
sys_read(int16_t fd, uint16_t buf, uint16_t n)
{
	uint8_t b[512];
	uint16_t got = 0;

	check_farptr();
	if (fd < 0 || fd >= NFD || hostfd[fd] < 0) {
		set_errno(EBADF);
		return -1;
	}
	if (n > sizeof(b))
		astrap("a read of more than one block");
	while (got < n) {
		ssize_t r = read(hostfd[fd], b + got, (size_t)(n - got));

		if (r < 0) {
			if (errno == EINTR)
				continue;
			if (got)
				break;
			set_errno(errno);
			return -1;
		}
		if (r == 0)
			break;
		got = (uint16_t)(got + r);
		if (hostfd[fd] == 0 || isatty(hostfd[fd]))
			break;		/* a terminal or a pipe: what came */
	}
	for (uint16_t i = 0; i < got; i++)
		wb((uint16_t)(buf + i), b[i]);
	return (int16_t)got;
}

static int16_t
sys_write(int16_t fd, uint16_t buf, uint16_t n)
{
	uint8_t b[512];
	uint16_t i;

	check_farptr();
	if (fd < 0 || fd >= NFD || hostfd[fd] < 0) {
		set_errno(EBADF);
		return -1;
	}
	if (n > sizeof(b))
		astrap("a write of more than one block");
	for (i = 0; i < n; i++)
		b[i] = (uint8_t)UB((uint16_t)(buf + i));
	host_write(hostfd[fd], b, n);
	return (int16_t)n;
}

static int32_t
sys_lseek(int16_t fd, int32_t off, int16_t whence)
{
	off_t r;

	check_farptr();
	if (fd < 0 || fd >= NFD || hostfd[fd] < 0) {
		set_errno(EBADF);
		return -1;
	}
	r = lseek(hostfd[fd], (off_t)off, whence == 0 ? SEEK_SET : whence == 1
	    ? SEEK_CUR : SEEK_END);
	if (r < 0) {
		set_errno(errno);
		return -1;
	}
	return (int32_t)r;
}

/*
 * isatty() (gtty()): the host's answer for the file the descriptor is.
 * The emulator says "not a terminal" for every file.
 */
static int16_t
sys_isatty(int16_t fd)
{
	check_farptr();
	if (fd < 0 || fd >= NFD || hostfd[fd] < 0)
		return 0;
	return isatty(hostfd[fd]) ? 1 : 0;
}

int16_t
c_unlink(uint16_t name)
{
	char path[4096];

	check_farptr();
	host_name(name, path, sizeof(path));
	if (unlink(path) < 0) {
		set_errno(errno);
		return -1;
	}
	return 0;
}

/*
 * EXTENSION (the rule AS-19, asrules/as_19.c): whether a file of that name
 * is there - a question of the port's, answered on the host; the image
 * (errno) is left as it is.
 */
int
as_file_exists(uint16_t name)
{
	char path[4096];

	host_name(name, path, sizeof(path));
	return access(path, F_OK) == 0;
}

static int16_t
sys_access(uint16_t name, int16_t mode)
{
	char path[4096];

	check_farptr();
	host_name(name, path, sizeof(path));
	if (access(path, mode == 0 ? F_OK : mode) < 0) {
		set_errno(errno);
		return -1;
	}
	return 0;
}

/* getpid(): the host's, as the emulator gives it (15 bits, never 0) */
static int16_t
sys_getpid(void)
{
	int p = (int)(getpid() & 0x7fff);

	return (int16_t)(p ? p : 1);
}

/* ---- the binary's stdio on the image ----------------------------------- */

#define	FLAG(iop)	UB((uint16_t)((iop) + F_FLAG))
#define	S_FLAG(iop, v)	wb((uint16_t)((iop) + F_FLAG), (v))
#define	FILENO(iop)	rb((uint16_t)((iop) + F_FILE))
#define	PTR(iop)	rw((uint16_t)((iop) + F_PTR))
#define	CNT(iop)	RI((uint16_t)((iop) + F_CNT))
#define	BASE(iop)	rw((uint16_t)((iop) + F_BASE))
#define	S_PTR(iop, v)	ww((uint16_t)((iop) + F_PTR), (uint16_t)(v))
#define	S_CNT(iop, v)	ww((uint16_t)((iop) + F_CNT), (uint16_t)(v))
#define	S_BASE(iop, v)	ww((uint16_t)((iop) + F_BASE), (uint16_t)(v))

/*
 * _filbuf() (text 4bf8): a FILE without a buffer gets one from malloc()
 * (_IOMYBUF), or, unbuffered or when malloc() fails, its byte of
 * smallbuf[].
 */
static int16_t
filbuf(uint16_t iop)
{
	int16_t n;
	uint16_t p;

	if (FLAG(iop) & IO_RW)
		S_FLAG(iop, FLAG(iop) | IO_READ);
	if (!(FLAG(iop) & IO_READ) || (FLAG(iop) & IO_STRG))
		return -1;
	while (BASE(iop) == 0) {
		if (FLAG(iop) & IO_NBF) {
			S_BASE(iop, (uint16_t)(SMALLBUF + FILENO(iop)));
			break;
		}
		S_BASE(iop, c_malloc(512));
		if (BASE(iop) != 0) {
			S_FLAG(iop, FLAG(iop) | IO_MYBUF);
			break;
		}
		S_FLAG(iop, FLAG(iop) | IO_NBF);
	}
	S_PTR(iop, BASE(iop));
	n = sys_read(FILENO(iop), PTR(iop), (FLAG(iop) & IO_NBF) ? 1 : 512);
	S_CNT(iop, n);
	S_CNT(iop, CNT(iop) - 1);
	if (CNT(iop) >= 0) {
		p = PTR(iop);
		n = (int16_t)UB(p);
		S_PTR(iop, p + 1);
		return n;
	}
	if (CNT(iop) == -1) {
		S_FLAG(iop, FLAG(iop) | IO_EOF);
		if (FLAG(iop) & IO_RW)
			S_FLAG(iop, FLAG(iop) & ~IO_READ);
	} else
		S_FLAG(iop, FLAG(iop) | IO_ERR);
	S_CNT(iop, 0);
	return -1;
}

/* getc(), the macro */
int16_t
c_getc(uint16_t iop)
{
	uint16_t p;

	S_CNT(iop, CNT(iop) - 1);
	if (CNT(iop) < 0)
		return filbuf(iop);
	p = PTR(iop);
	S_PTR(iop, p + 1);
	return (int16_t)UB(p);
}

/* fflush() (text 54ce) */
static int16_t
c_fflush(uint16_t iop)
{
	uint16_t base;
	int16_t n;

	if ((FLAG(iop) & (IO_WRT | IO_NBF)) == IO_WRT && (base = BASE(iop)) != 0
	    && (n = (int16_t)(uint16_t)(PTR(iop) - base)) > 0) {
		S_PTR(iop, base);
		S_CNT(iop, 512);
		if (sys_write(FILENO(iop), base, (uint16_t)n) != n) {
			S_FLAG(iop, FLAG(iop) | IO_ERR);
			return -1;
		}
	}
	return 0;
}

/*
 * _flsbuf() (text 53b4): stdout without a buffer gets _sobuf unless it is
 * a terminal (then it is unbuffered); another FILE gets one from
 * malloc() (_IOMYBUF), or is unbuffered when malloc() fails.
 */
static int16_t
flsbuf(int16_t c, uint16_t iop)
{
	uint16_t base;
	int16_t n, w;

	if (FLAG(iop) & IO_RW) {
		S_FLAG(iop, FLAG(iop) | IO_WRT);
		S_FLAG(iop, FLAG(iop) & ~IO_EOF);
	}
	for (;;) {
		if (FLAG(iop) & IO_NBF) {
			uint8_t ch = (uint8_t)c;

			check_farptr();
			n = 1;
			if (FILENO(iop) < 0 || FILENO(iop) >= NFD
			    || hostfd[FILENO(iop)] < 0)
				w = -1;
			else {
				host_write(hostfd[FILENO(iop)], &ch, 1);
				w = 1;
			}
			S_CNT(iop, 0);
			break;
		}
		if ((base = BASE(iop)) == 0) {
			if (iop == STDOUT) {
				if (sys_isatty(FILENO(iop))) {
					S_FLAG(iop, FLAG(iop) | IO_NBF);
					continue;
				}
				S_BASE(iop, SOBUF);
				S_PTR(iop, SOBUF);
				continue;
			}
			base = c_malloc(512);
			S_BASE(iop, base);
			if (base == 0) {
				S_FLAG(iop, FLAG(iop) | IO_NBF);
				continue;
			}
			S_FLAG(iop, FLAG(iop) | IO_MYBUF);
			n = w = 0;
		} else {
			n = w = (int16_t)(uint16_t)(PTR(iop) - base);
			if (n > 0) {
				S_PTR(iop, base);
				w = sys_write(FILENO(iop), base, (uint16_t)n);
			}
		}
		S_CNT(iop, 0x1ff);
		wb(base, c);
		S_PTR(iop, base + 1);
		break;
	}
	if (n != w) {
		S_FLAG(iop, FLAG(iop) | IO_ERR);
		return -1;
	}
	return c;
}

/* putc(), the macro: the count, then the byte */
int16_t
c_putc(int16_t c, uint16_t iop)
{
	uint16_t p;

	S_CNT(iop, CNT(iop) - 1);
	if (CNT(iop) < 0)
		return flsbuf(c, iop);
	p = PTR(iop);
	S_PTR(iop, p + 1);
	wb(p, c);
	return (int16_t)(signed char)c;
}

/* getw() (text 4b5a) */
int16_t
c_getw(uint16_t iop)
{
	int16_t lo = c_getc(iop);

	if (FLAG(iop) & IO_EOF)
		return -1;
	return (int16_t)((uint16_t)c_getc(iop) << 8 | (uint16_t)lo);
}

/* putw() (text 4bae) */
int16_t
c_putw(int16_t w, uint16_t iop)
{
	c_putc(w, iop);
	c_putc((int16_t)((uint16_t)w >> 8), iop);
	return w;
}

/* fclose() (text 5568) */
int16_t
c_fclose(uint16_t iop)
{
	int16_t r = -1;

	if ((FLAG(iop) & (IO_READ | IO_WRT | IO_RW)) && !(FLAG(iop) & IO_STRG)) {
		r = c_fflush(iop);
		if (sys_close(FILENO(iop)) < 0)
			r = -1;
		if (FLAG(iop) & IO_MYBUF)
			c_free(BASE(iop));
		if (FLAG(iop) & (IO_MYBUF | IO_NBF))
			S_BASE(iop, 0);
	}
	S_FLAG(iop, 0);
	S_CNT(iop, 0);
	return r;
}

/* the binary's _create (574c): creat(name, 0666), reopened for "+" */
static int16_t
create(uint16_t name, int16_t plus)
{
	int16_t fd;

	fd = sys_creat(name, 0666);
	if (plus && fd >= 0) {
		sys_close(fd);
		fd = sys_open(name, 2);
	}
	return fd;
}

/* _endopen() (text 566a) */
static uint16_t
endopen(uint16_t name, uint16_t mode, uint16_t iop)
{
	int16_t plus, fd;

	if (iop == 0)
		return 0;
	plus = rb((uint16_t)(mode + 1)) == '+';
	switch (rb(mode)) {
	case 'a':
		fd = sys_open(name, plus ? 2 : 1);
		if (fd < 0 && RI(ERRNO) == 2)
			fd = create(name, plus);
		(void)sys_lseek(fd, 0, 2);
		break;
	case 'r':
		fd = sys_open(name, plus ? 2 : 0);
		break;
	case 'w':
		fd = create(name, plus);
		break;
	default:
		return 0;
	}
	if (fd < 0)
		return 0;
	S_CNT(iop, 0);
	wb((uint16_t)(iop + F_FILE), fd);
	if (plus)
		S_FLAG(iop, FLAG(iop) | IO_RW);
	else if (rb(mode) == 'r')
		S_FLAG(iop, FLAG(iop) | IO_READ);
	else
		S_FLAG(iop, FLAG(iop) | IO_WRT);
	return iop;
}

/* fopen() (text 45b2): _findiop() (5786), then _endopen() */
uint16_t
c_fopen(uint16_t name, uint16_t mode)
{
	uint16_t iop;

	for (iop = STDIN; FLAG(iop) & (IO_READ | IO_WRT | IO_RW); iop += 8)
		if (iop >= rw(LASTBUF))
			return endopen(name, mode, 0);
	return endopen(name, mode, iop);
}

/* fseek() (text 4368) */
int16_t
c_fseek(uint16_t iop, int32_t offset, int16_t ptrname)
{
	int32_t p;
	int16_t c;

	S_FLAG(iop, FLAG(iop) & ~IO_EOF);
	if (FLAG(iop) & IO_READ) {
		if (ptrname < 2 && BASE(iop) && !(FLAG(iop) & IO_NBF)) {
			c = CNT(iop);
			p = offset;
			if (ptrname == 0)
				p += (int32_t)c - sys_lseek(FILENO(iop), 0, 1);
			else
				offset -= c;
			if (!(FLAG(iop) & IO_RW) && c > 0 && p <= c
			    && p >= (int32_t)(int16_t)(BASE(iop) - PTR(iop))) {
				S_PTR(iop, PTR(iop) + (uint16_t)p);
				S_CNT(iop, CNT(iop) - (int16_t)p);
				return 0;
			}
		}
		if (FLAG(iop) & IO_RW) {
			S_PTR(iop, BASE(iop));
			S_FLAG(iop, FLAG(iop) & ~IO_READ);
		}
		p = sys_lseek(FILENO(iop), offset, ptrname);
		S_CNT(iop, 0);
	} else if (FLAG(iop) & (IO_WRT | IO_RW)) {
		c_fflush(iop);
		if (FLAG(iop) & IO_RW) {
			S_CNT(iop, 0);
			S_FLAG(iop, FLAG(iop) & ~IO_WRT);
			S_PTR(iop, BASE(iop));
		}
		p = sys_lseek(FILENO(iop), offset, ptrname);
	} else
		p = 0;
	return p == -1 ? -1 : 0;
}

/* rewind() (text 44b4) */
void
c_rewind(uint16_t iop)
{
	c_fflush(iop);
	(void)sys_lseek(FILENO(iop), 0, 0);
	S_CNT(iop, 0);
	S_PTR(iop, BASE(iop));
	S_FLAG(iop, FLAG(iop) & ~(IO_ERR | IO_EOF));
	if (FLAG(iop) & IO_RW)
		S_FLAG(iop, FLAG(iop) & ~(IO_READ | IO_WRT));
}

/* fwrite() (text 454e) */
uint16_t
c_fwrite(uint16_t ptr, uint16_t size, uint16_t n, uint16_t iop)
{
	uint16_t ndone = 0, s;

	if (size)
		for (; ndone < n; ndone++) {
			s = size;
			do {
				c_putc(rb(ptr), iop);
				ptr++;
			} while (--s);
			if (FLAG(iop) & IO_ERR)
				break;
		}
	return ndone;
}

/* fgets() (text 4288) */
uint16_t
c_fgets(uint16_t s, int16_t n, uint16_t iop)
{
	uint16_t cs = s;
	int16_t c = 0;

	while (--n > 0 && (c = c_getc(iop)) >= 0) {
		wb(cs++, c);
		if (c == '\n')
			break;
	}
	if (c < 0 && cs == s)
		return 0;
	wb(cs++, 0);
	return s;
}

/* _stbuf() (text 55e8): an unbuffered stdout gets _sobuf for one call */
static int16_t
stbuf(uint16_t iop)
{
	if (iop == STDOUT && (FLAG(iop) & IO_NBF) && BASE(iop) == 0) {
		S_FLAG(iop, FLAG(iop) & ~IO_NBF);
		S_PTR(iop, SOBUF);
		S_BASE(iop, SOBUF);
		S_CNT(iop, 0);
		return 1;
	}
	return 0;
}

/* _ftbuf() (text 5638) */
static void
ftbuf(uint16_t iop, int16_t flag)
{
	if (flag) {
		c_fflush(iop);
		S_FLAG(iop, FLAG(iop) | IO_NBF);
		S_PTR(iop, 0);
		S_BASE(iop, 0);
		S_CNT(iop, 0);
	}
}

/* fputs() (text 42f0) */
int16_t
c_fputs(uint16_t s, uint16_t iop)
{
	int16_t f = stbuf(iop), r = 0, c;

	while ((c = rb(s++)) != 0)
		r = c_putc(c, iop);
	ftbuf(iop, f);
	return r;
}

/* ---- the binary's _doprnt() (text 4cb6) -------------------------------- */

static int
fmt_num(uint16_t *fmt, const uint16_t *args, int nargs, int *k)
{
	int n = 0;

	if (rb(*fmt) == '*') {
		(*fmt)++;
		if (*k >= nargs)
			astrap("a printf argument the original does not pass");
		return (int16_t)args[(*k)++];
	}
	while (rb(*fmt) >= '0' && rb(*fmt) <= '9') {
		n = n * 10 + rb(*fmt) - '0';
		if (n > 0x7fff)
			astrap("a printf width the port does not model");
		(*fmt)++;
	}
	return n;
}

/*
 * _doprnt() for what a format of as's can hold: text, and '%' with an
 * optional '-', an optional '0' fill, a width and a precision, then d, o,
 * x, u (a word, no precision), c (a char; 0 writes nothing) or s (a string
 * in the image; a null pointer is "(null)"; the precision is its most
 * characters). Any other character after the '%' is written itself. The
 * long and floating conversions are refused: as's own formats use %s, %d,
 * %c, %5d, %04x and %02x. The output goes through putc() into the FILE's
 * buffer in the image; _doprnt()'s own work area (73ec ..) is not
 * written - nothing of as reads it.
 */
static void
doprnt(uint16_t fmt, const uint16_t *args, int nargs, uint16_t iop)
{
	int k = 0;

	for (;;) {
		char buf[40];
		const char *s = NULL;
		int len = 0, ljust = 0, width, prec, i;
		int fill = ' ';
		int16_t c = rb(fmt++);
		uint16_t str = 0;

		if (c == 0)
			return;
		if (c != '%') {
			c_putc((int16_t)(uint8_t)c, iop);
			continue;
		}
		if (rb(fmt) == '-') {
			ljust = 1;
			fmt++;
		}
		if (rb(fmt) == '0') {
			fill = '0';
			fmt++;
		}
		width = fmt_num(&fmt, args, nargs, &k);
		prec = 0;
		if (rb(fmt) == '.') {
			fmt++;
			prec = fmt_num(&fmt, args, nargs, &k);
		}
		if (width < 0)
			astrap("a negative printf width (not modelled)");
		c = rb(fmt++);
		switch (c) {
		case 'd': case 'o': case 'x': case 'u':
			if (prec != 0)
				astrap("a printf precision of a number (not "
				    "modelled)");
			/* FALLTHROUGH */
		case 'c': case 's':
			if (k >= nargs)
				astrap("a printf argument the original does not pass");
			break;
		case 'D': case 'O': case 'X': case 'U': case 'l': case 'L':
		case 'e': case 'f': case 'g': case 'r': case 0:
			astrap("a printf conversion the port's printf does not have");
		default:
			buf[0] = (char)c;
			s = buf;
			len = 1;
			break;
		}
		switch (c) {
		case 'd':
			len = snprintf(buf, sizeof(buf), "%d", (int16_t)args[k++]);
			s = buf;
			break;
		case 'u':
			len = snprintf(buf, sizeof(buf), "%u", (unsigned)args[k++]);
			s = buf;
			break;
		case 'o':
			len = snprintf(buf, sizeof(buf), "%o", (unsigned)args[k++]);
			s = buf;
			break;
		case 'x':
			len = snprintf(buf, sizeof(buf), "%x", (unsigned)args[k++]);
			s = buf;
			break;
		case 'c':
			buf[0] = (char)(args[k++] & 0377);
			s = buf;
			len = buf[0] != 0;
			fill = ' ';
			break;
		case 's':
			fill = ' ';
			str = args[k++];
			if (str == 0)
				str = S_NULL;
			for (len = 0; rb((uint16_t)(str + len)) != 0; )
				if (++len == prec)
					break;
			break;
		}
		if (!ljust) {
			if (fill == '0' && s != NULL && len > 0 && s[0] == '-'
			    && len < width) {
				c_putc('-', iop);
				s++;
				len--;
				width--;
			}
			for (i = len; i < width; i++)
				c_putc((int16_t)fill, iop);
		}
		for (i = 0; i < len; i++)
			c_putc(s != NULL ? (int16_t)(uint8_t)s[i]
			    : (int16_t)UB((uint16_t)(str + i)), iop);
		if (ljust)
			for (i = len; i < width; i++)
				c_putc((int16_t)fill, iop);
	}
}

/* fprintf() (text 4b2c): _doprnt(), no _stbuf() */
void
c_fprintf(uint16_t iop, uint16_t fmt, const uint16_t *args, int nargs)
{
	doprnt(fmt, args, nargs, iop);
}

/* exit() (text 57ae): _cleanup() (5540) closes every FILE up to _lastbuf */
void
as_exit(int16_t status)
{
	uint16_t iop;

	rule_as_19(status);	/* AS-19: no intermediate file left (asrules/) */
	for (iop = STDIN; iop < rw(LASTBUF); iop = (uint16_t)(iop + 8))
		c_fclose(iop);
	check_farptr();
	exit(status & 0377);
}

/* ---- mktemp(), strcmp(), strcpy(), strncpy(), strlen() ------------------ */

/* mktemp() (text 5d06): the trailing X's the pid, then a letter in the
   first of them while the name exists */
uint16_t
c_mktemp(uint16_t as)
{
	uint16_t s = as;
	uint16_t pid = (uint16_t)sys_getpid();
	int16_t c;

	while (rb(s++) != 0)
		;
	s--;
	while (rb(--s) == 'X') {
		wb(s, pid % 10 + '0');
		pid /= 10;
	}
	s++;
	for (c = 'a'; sys_access(as, 0) != -1; c++) {
		if (c == 'z')
			return S_SLASH;
		wb(s, c);
	}
	/* EXTENSION: the name on the host, for astrap() */
	host_name(as, tmphost, sizeof(tmphost));
	return as;
}

/*
 * strcmp() (text 5e60, cmpsb): the bytes compared unsigned; equal is 0,
 * the first string ending first -1, a greater byte of the first 1, a
 * smaller one 0xff00.
 */
int16_t
c_strcmp(uint16_t s1, uint16_t s2)
{
	for (;;) {
		uint8_t a = (uint8_t)UB(s1++), b = (uint8_t)UB(s2++);

		if (a == 0)
			return a < b ? -1 : 0;
		if (a != b)
			return a < b ? (int16_t)(uint16_t)0xff00 : 1;
	}
}

/* strcpy() (text 5e82, movsb) */
uint16_t
c_strcpy(uint16_t s1, uint16_t s2)
{
	uint16_t os1 = s1;
	int16_t c;

	do {
		c = rb(s2++);
		wb(s1++, c);
	} while (c);
	return os1;
}

/* strncpy() (text 5e9a): at most n bytes, the rest of n zero */
uint16_t
c_strncpy(uint16_t s1, uint16_t s2, uint16_t n)
{
	uint16_t os1 = s1;
	int16_t c;

	if (n == 0)
		return os1;
	do {
		c = rb(s2++);
		wb(s1++, c);
	} while (--n && c);
	while (n--)
		wb(s1++, 0);
	return os1;
}

/* strlen() (text 5ebe) */
uint16_t
c_strlen(uint16_t s)
{
	uint16_t n = 0;

	while (rb(s++) != 0)
		n++;
	return n;
}

/* ---- atof() and the floating stack (text 468e, 45f8, 4623) -------------- */

/*
 * do_float()'s atof(buf) and fstdp: the double's 8 bytes. atof() (text
 * 468e) is v7's on the binary's floating-point runtime; fltconst.c
 * re-enacts it (and the runtime's zero), from the text atof() reads: a
 * prefix of buf - blanks, a sign, digits, a '.', digits, an e or E with a
 * sign and digits. An overflow of the arithmetic raises SIGFPE: onfpe(),
 * atof_range(). The texts whose bytes are not known (fltconst.h:
 * FLT_UNKNOWN, FLT_ROUNDING) are refused. In the corrected mode the
 * conversion runs on the corrected copy of libc.a's runtime (docs/RULES.md,
 * L-05).
 */
static int atof_grown;

/*
 * The frames of do_float() and atof() in the original's stack: do_float()
 * is called from yyparse() (text 19b9), yyparse() from main(), main() from
 * crt0 with the argument words - always the same depth, so the frames
 * stand at fixed distances below them (measured under the emulator with
 * four command lines): do_float()'s BP 0x168 below, its buffer at
 * -0x44(bp), atof()'s BP 0x5c below do_float()'s.
 */
#define	DF_BP		0x168	/* sp0 - do_float()'s BP */
#define	DF_BUF		0x44	/* do_float()'s BP - its buffer */
#define	ATOF_BP		0x5c	/* do_float()'s BP - atof()'s BP */
#define	ATOF_RET	0x2b32	/* atof()'s return into do_float() */

/*
 * SIGFPE in atof() (fltconst.h, FltFault): onfpe()'s error() prints, as
 * its second string, the word above its one argument - the interrupted
 * fmuld's SI, which points at an operand in atof()'s frame. So the text
 * printed is that frame from the operand up to the first 0 byte: exp5,
 * flexp, fl (from the operand on), then atof()'s saved SI and DI
 * (do_float()'s: the buffer and the place of its 0), the saved BP, the
 * return into do_float() and atof()'s argument, the buffer. Above that
 * lies the part of do_float()'s frame under its double, which holds what
 * earlier calls left there - not modelled: a text that runs into it is
 * refused, as is an overflow elsewhere than in a fmuld of atof()'s.
 */
static NORETURN void
atof_range(int16_t n, const FltFault *f)
{
	uint8_t b[24 + 10];
	size_t k = 0, len;
	uint16_t df = (uint16_t)(sp0 - DF_BP), buf = (uint16_t)(df - DF_BUF);
	uint16_t w[5], a;
	int i;

	switch (f->site) {
	case FLT_AT_EXP5:
		memcpy(b + k, f->exp5, 8);
		k += 8;
		/* FALLTHROUGH */
	case FLT_AT_FLEXP:
		memcpy(b + k, f->flexp, 8);
		k += 8;
		/* FALLTHROUGH */
	case FLT_AT_FL:
		memcpy(b + k, f->fl, 8);
		k += 8;
		break;
	default:
		astrap("an overflow in atof() outside its fmuld of exp5, flexp "
		    "or fl (onfpe()'s message prints what SI points at)");
	}
	w[0] = buf;			/* do_float()'s SI */
	w[1] = (uint16_t)(buf + n);	/* its DI: the buffer's 0 */
	w[2] = df;			/* the saved BP */
	w[3] = ATOF_RET;
	w[4] = buf;			/* atof()'s argument */
	for (i = 0; i < 5; i++) {
		b[k++] = (uint8_t)(w[i] & 0xff);
		b[k++] = (uint8_t)(w[i] >> 8);
	}
	for (len = 0; len < k && b[len] != 0; len++)
		;
	if (len == k)
		astrap("the overflow message's text runs past atof()'s frame "
		    "into do_float()'s, which holds what earlier calls left "
		    "(not modelled)");
	a = as_push((uint16_t)(len + 1));
	for (i = 0; i <= (int)len; i++)
		wb((uint16_t)(a + i), i < (int)len ? b[i] : 0);
	as_fpe_si(a);
	onfpe();
}

void
c_atof(uint16_t buf, int16_t nbuf, uint8_t out[8])
{
	char t[256];
	size_t n = 0;
	uint16_t p = buf;
	int16_t c;
	FltStatus st;
	FltFault fault;

	/*
	 * The first atof() is the deepest the original's stack goes: its
	 * chkstk grows the stack through crt0's far pointer at word 2, which
	 * an operand (bp) before any value has zeroed (mkmodrm(), AS-06) -
	 * the original then jumps to its own start and does not come back
	 * (it loops or crashes). Later calls stay above the new limit.
	 */
	if (!atof_grown) {
		atof_grown = 1;
		if (rw(2) != 4 || rw(4) != 0x1000)
			astrap("the stack grown through crt0's far pointer, written "
			    "over by (bp) before any value (AS-06): the original "
			    "jumps to its start");
	}

	/* the prefix atof() reads, kept as it stands */
	while (rb(p) == ' ')
		p++;
	c = rb(p);
	if (c == '-' || c == '+')
		t[n++] = (char)c, p++;
	while (rb(p) >= '0' && rb(p) <= '9') {
		if (n >= sizeof(t) - 8)
			astrap("a floating constant longer than the port takes");
		t[n++] = (char)rb(p++);
	}
	if (rb(p) == '.') {
		t[n++] = '.';
		p++;
		while (rb(p) >= '0' && rb(p) <= '9') {
			if (n >= sizeof(t) - 8)
				astrap("a floating constant longer than the port "
				    "takes");
			t[n++] = (char)rb(p++);
		}
	}
	c = rb(p);
	if (c == 'e' || c == 'E') {
		int16_t e = 0, neg = 0;

		p++;
		c = rb(p);
		if (c == '+')
			p++;
		else if (c == '-') {
			neg = 1;
			p++;
		}
		/* atof()'s eexp is an int: 16 bits, wrapping */
		while (rb(p) >= '0' && rb(p) <= '9')
			e = (int16_t)((uint16_t)e * 10 + (uint16_t)(rb(p++) - '0'));
		if (neg)
			e = (int16_t)(0 - (uint16_t)e);
		n += (size_t)snprintf(t + n, sizeof(t) - n, "e%d", e);
	}
	t[n] = '\0';
	st = rule_l_05(t, n, out, &fault);	/* RULE L-05 */
	if (st == FLT_RANGE) {
		rule_as_03();	/* AS-03: the overflow message alone (asrules/) */
		atof_range(nbuf, &fault);
	}
	if (st != FLT_OK)
		astrap("a floating constant whose bytes are not known "
		    "(fltconst.h)");
}

/* ---- signals ------------------------------------------------------------ */

static void
on_signal(int sig)
{
	(void)sig;
	if (tmphost[0])
		unlink(tmphost);
	_exit(4);
}

/*
 * main()'s signal(SIGINT/SIGHUP, onintr) where they are not ignored:
 * onintr() closes and removes the intermediate file and exits with 4.
 * The port removes the file and exits with 4 (the closing writes only
 * into the file that is removed).
 */
void
as_signals(void)
{
	struct sigaction sa, old;
	int sigs[2] = { SIGINT, SIGHUP };
	int i;

	for (i = 0; i < 2; i++) {
		if (sigaction(sigs[i], NULL, &old) == 0 && old.sa_handler == SIG_IGN)
			continue;
		memset(&sa, 0, sizeof(sa));
		sa.sa_handler = on_signal;
		sigemptyset(&sa.sa_mask);
		sigaction(sigs[i], &sa, NULL);
	}
}
