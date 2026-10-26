#include <stdio.h>
#include <stdlib.h>

struct node { struct node* next; };

static struct node* z(struct node* n) {
    struct node* t = n;
    n = malloc(sizeof(struct node));
    n->next = t;
    return n;
}

static struct node* create_numeral(int n) {
    struct node* s = 0;
    for (int i = 0; i < n; i++) s = z(s);
    return s;
}

static int compare(struct node* n, struct node* o) {
    for (; n && o; n = n->next, o = o->next);
    return (n != NULL || o != NULL);
}

static void decode(int* p) {
    int n = 128;
    do {
        *p ^= 0x63; p++;
        *p ^= 48;   p++;
        *p <<= 4;   p++;
        *p <<= 2;   p++;
        *p *= 55;   p++;
        *p += 97;   p++;
        *p += 44;   p++;
    } while (--n > 0);
}

static void copy_to_int(int* d, char* s) {
    int n = 128;
    do {
        *d++ = *s++; *d++ = *s++; *d++ = *s++; *d++ = *s++;
        *d++ = *s++; *d++ = *s++; *d++ = *s++; *d++ = *s++;
    } while (--n > 0);
}

int main(void) {
    char b[1024];
    int i[1024];

    fgets(b, 1024, stdin);
    copy_to_int(i, b);
    decode(i);

    return 0;
}