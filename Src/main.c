#include <stdint.h>

// Базові адреси периферії (точно як у Дениса)
#define RCC_BASE      0x40023800UL
#define GPIOA_BASE    0x40020000UL
#define GPIOD_BASE    0x40020C00UL
#define SYSCFG_BASE   0x40013800UL
#define EXTI_BASE     0x40013C00UL

// Регістри тактування
#define RCC_AHB1ENR   (*(volatile uint32_t *)(RCC_BASE + 0x30))
#define RCC_APB2ENR   (*(volatile uint32_t *)(RCC_BASE + 0x44))

// Регістри GPIO
#define GPIO_MODER(base) (*(volatile uint32_t *)((base) + 0x00))
#define GPIO_BSRR(base)  (*(volatile uint32_t *)((base) + 0x18))

// Регістри EXTI та SYSCFG
#define SYSCFG_EXTICR1 (*(volatile uint32_t *)(SYSCFG_BASE + 0x08))
#define EXTI_IMR       (*(volatile uint32_t *)(EXTI_BASE + 0x00))
#define EXTI_RTSR      (*(volatile uint32_t *)(EXTI_BASE + 0x08))
#define EXTI_FTSR      (*(volatile uint32_t *)(EXTI_BASE + 0x0C))
#define EXTI_PR        (*(volatile uint32_t *)(EXTI_BASE + 0x14))

// Контролер переривань NVIC
#define NVIC_ISER0     (*(volatile uint32_t *)0xE000E100UL)

// Світлодіоди STM32F4 Discovery
#define LED_GREEN  (1U << 12)
#define LED_ORANGE (1U << 13)
#define LED_RED    (1U << 14)
#define LED_BLUE   (1U << 15)

// Номер поточного кроку
volatile uint32_t led_step = 0;

// Вимкнення всіх світлодіодів
void leds_off(void)
{
    GPIO_BSRR(GPIOD_BASE) = (LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE) << 16;
}

// Відображення стану світлодіодів за Варіантом №2 (накопичення)
void show_leds(void)
{
    if (led_step == 0) {
        leds_off(); // Стан 0: все вимкнено
    }
    if (led_step >= 1) {
        GPIO_BSRR(GPIOD_BASE) = LED_GREEN;  // Крок 1: горить зелений
    }
    if (led_step >= 2) {
        GPIO_BSRR(GPIOD_BASE) = LED_ORANGE; // Крок 2: додається помаранчевий
    }
    if (led_step >= 3) {
        GPIO_BSRR(GPIOD_BASE) = LED_RED;    // Крок 3: додається червоний
    }
    if (led_step >= 4) {
        GPIO_BSRR(GPIOD_BASE) = LED_BLUE;   // Крок 4: додається синій (горять усі 4)
    }
}

// Обробник переривання кнопки PA0 (назва має бути копією з таблиці векторів)
void EXTI0_IRQHandler(void)
{
    // Перевірка прапорця переривання лінії EXTI0
    if (EXTI_PR & 1U)
    {
        EXTI_PR = 1U; // Скидання прапорця (запис 1 очищує його)
        led_step++;   // Переходимо до наступного кроку

        if (led_step > 4)
        {
            led_step = 0; // Після 4 кроку (усі горять) на 5-те натискання все гасне
        }

        show_leds();  // Оновлюємо діоди
    }
}

int main(void)
{
    // Увімкнення тактування портів GPIOA (кнопка), GPIOD (діоди) та системного блоку SYSCFG
    RCC_AHB1ENR |= (1U << 0) | (1U << 3);
    RCC_APB2ENR |= (1U << 14);

    // Налаштування PD12-PD15 як виходи (Output, режим 01)
    GPIO_MODER(GPIOD_BASE) &= ~((3U << 24) | (3U << 26) | (3U << 28) | (3U << 30));
    GPIO_MODER(GPIOD_BASE) |= ((1U << 24) | (1U << 26) | (1U << 28) | (1U << 30));

    // Налаштування PA0 як вхід для кнопки (режим 00)
    GPIO_MODER(GPIOA_BASE) &= ~(3U << 0);

    // Зв'язуємо лінію EXTI0 з портом А (кнопка PA0) через системну конфігурацію
    SYSCFG_EXTICR1 &= ~0xFU;

    // Налаштування лінії зовнішнього переривання EXTI0
    EXTI_IMR  |= 1U;  // Дозволяємо переривання від лінії 0
    EXTI_RTSR |= 1U;  // Спрацювання по натисканню (Rising edge)
    EXTI_FTSR &= ~1U; // Вимикаємо спрацювання по відпусканню
    EXTI_PR    = 1U;  // Очищуємо початковий прапорець

    // Дозволяємо переривання EXTI0 (IRQ 6) на рівні процесора в NVIC
    NVIC_ISER0 = (1U << 6);

    // Початковий стан — все вимкнено
    leds_off();

    while (1)
    {
        // Чекаємо на апаратне переривання в режимі енергозбереження
        __asm volatile ("wfi");
    }
}
