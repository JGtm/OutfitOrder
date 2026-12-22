// Hors du jeu : place une copie du script en memoire, charge le vrai plugin, controle ce qu'il change.  essai.exe script.bin plugin.asi
#include <windows.h>
#include <cstdio>
#include <vector>
#include <cstring>
int bad = 0;
void check(const char* n, bool ok) { printf("%s : %s\n", ok ? "OK    " : "ECHEC ", n); if (!ok) bad++; }
int main(int c, char** v) {
    FILE* f = fopen(v[1], "rb"); fseek(f, 0, SEEK_END); size_t n = ftell(f); rewind(f); std::vector<unsigned char> o(n); fread(o.data(), 1, n, f); fclose(f);
    unsigned char* r = (unsigned char*)VirtualAlloc(0, n + 0x100000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    unsigned char* b = (unsigned char*)(((size_t)r + 0xFFFFF) & ~(size_t)0xFFFFF);
    const size_t A = 0x180 + 0x22EB8B, B = 0x180 + 0x22ECCB;
    std::vector<unsigned char> want = o; unsigned char x[] = {0x69, 0x19, 0x80}, y[] = {0x69, 0x19, 0x53}; memcpy(&want[A], x, 3); memcpy(&want[B], y, 3);
    std::vector<unsigned char> alien = o; alien[0x180 + 0x22E92F + 100] ^= 1;
    memcpy(b, alien.data(), n); check("plugin charge", LoadLibraryA(v[2]) != 0);
    Sleep(8000); check("script modifie par autre chose : laisse intact", !memcmp(b, alien.data(), n));
    memcpy(b, o.data(), n); Sleep(4000); check("pas d'ecriture avant 5 s", !memcmp(b, o.data(), n));
    Sleep(9000); check("seuls les 6 octets prevus ont change", !memcmp(b, want.data(), n));
    memcpy(b, o.data(), n); Sleep(3000); check("script recharge : attente", !memcmp(b, o.data(), n));
    Sleep(5000); check("script recharge : corrige a nouveau", !memcmp(b, want.data(), n));
    return bad;
}
