/* Fixture: the same clear written so no constant is truncated. */
void fixture_good(unsigned char *x)
{
    *x = (uint8_t)(*x & 0xF7u);
}
