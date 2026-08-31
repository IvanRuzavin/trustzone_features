#include <stdint.h>

void hal_entry(void);

int main(void)
{
    hal_entry();
    for (;;)
    {
        __asm volatile ("nop");
    }
}
