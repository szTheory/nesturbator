/* Fixture: a cast of a bitwise-NOT constant, the shape MSVC rejects as C4310. */
void fixture_bad(unsigned char *x)
{
    *x = (uint8_t)~0x08u;
}
