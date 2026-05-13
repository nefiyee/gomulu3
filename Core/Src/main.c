
#include "main.h"
#define FLASH_USER_PAGE_ADDR   ((uint32_t)0x0800FC00)

TIM_HandleTypeDef htim2;

volatile uint8_t  blink_count        = 4;
volatile uint8_t  blink_done         = 0;
volatile uint8_t  led_state          = 0;
volatile uint32_t off_ticks          = 0;
volatile uint8_t  in_off_phase       = 0;
volatile uint8_t  btn_pressed        = 0;
volatile uint32_t btn_hold_ticks     = 0;
volatile uint8_t  factory_reset_done = 0;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);
void Flash_ErasePage(uint32_t page_addr);
void Flash_WriteHalfWord(uint32_t addr, uint16_t data);
uint16_t Flash_ReadHalfWord(uint32_t addr);
void Save_BlinkCount(void);
void Load_BlinkCount(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_TIM2_Init();
    Load_BlinkCount();
    HAL_TIM_Base_Start_IT(&htim2);

    while (1)
    {
        uint8_t btn_now = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET) ? 1 : 0;

        if (btn_now)
        {
            if (!btn_pressed)
            {
                btn_pressed = 1;
                btn_hold_ticks = 0;
                factory_reset_done = 0;
            }
        }
        else
        {
            if (btn_pressed)
            {
                btn_pressed = 0;
                if (!factory_reset_done)
                {
                    if (blink_count < 7)
                        blink_count++;
                    else
                        blink_count = 4;

                    blink_done   = 0;
                    in_off_phase = 0;
                    off_ticks    = 0;
                    led_state    = 0;
                    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
                    Save_BlinkCount();
                }
                factory_reset_done = 0;
            }
        }

        HAL_Delay(20);
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM2) return;

    if (btn_pressed)
    {
        btn_hold_ticks++;
        if (btn_hold_ticks >= 3 && !factory_reset_done)
        {
            factory_reset_done = 1;
            blink_count  = 4;
            blink_done   = 0;
            in_off_phase = 0;
            off_ticks    = 0;
            led_state    = 0;
            HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
            Save_BlinkCount();
        }
    }

    if (in_off_phase)
    {
        off_ticks++;
        if (off_ticks >= 5)
        {
            in_off_phase = 0;
            off_ticks    = 0;
            blink_done   = 0;
        }
    }
    else
    {
        if (blink_done < blink_count)
        {
            if (!led_state)
            {
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
                led_state = 1;
            }
            else
            {
                HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
                led_state = 0;
                blink_done++;
            }
        }
        else
        {
            in_off_phase = 1;
            off_ticks    = 0;
        }
    }
}

void Flash_ErasePage(uint32_t page_addr)
{
    HAL_FLASH_Unlock();
    FLASH_EraseInitTypeDef e = {0};
    uint32_t err = 0;
    e.TypeErase   = FLASH_TYPEERASE_PAGES;
    e.PageAddress = page_addr;
    e.NbPages     = 1;
    HAL_FLASHEx_Erase(&e, &err);
    HAL_FLASH_Lock();
}

void Flash_WriteHalfWord(uint32_t addr, uint16_t data)
{
    HAL_FLASH_Unlock();
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, addr, (uint64_t)data);
    HAL_FLASH_Lock();
}

uint16_t Flash_ReadHalfWord(uint32_t addr)
{
    return *(__IO uint16_t *)addr;
}

void Save_BlinkCount(void)
{
    Flash_ErasePage(FLASH_USER_PAGE_ADDR);
    Flash_WriteHalfWord(FLASH_USER_PAGE_ADDR, (uint16_t)blink_count);
}

void Load_BlinkCount(void)
{
    uint16_t val = Flash_ReadHalfWord(FLASH_USER_PAGE_ADDR);
    if (val > 7)
    {
        blink_count = 4;
        Save_BlinkCount();
    }
    else
    {
        blink_count = (uint8_t)val;
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState       = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL     = RCC_PLL_MUL9;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                     | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

static void MX_TIM2_Init(void)
{
    __HAL_RCC_TIM2_CLK_ENABLE();

    htim2.Instance               = TIM2;
    htim2.Init.Prescaler         = 7199;
    htim2.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim2.Init.Period            = 9999;
    htim2.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_Base_Init(&htim2);

    HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
    GPIO_InitStruct.Pin   = GPIO_PIN_13;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin  = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin   = GPIO_PIN_1;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {}
}
