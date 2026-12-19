#include <avr/io.h>

int main(void)
{
    DDRB |= (1U << PB5);
    PORTB |= (1U << PB5);

    while (1)
    {
    }

    return 0;
}
