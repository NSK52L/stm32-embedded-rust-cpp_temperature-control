/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm_customDriver.hpp"
#include <string.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
uint16_t regPID(uint32_t , uint32_t);
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
#define Tcmin 50
#define Tcmax 70
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
	stm_gpiogr leds(GPIOD), button_blue(GPIOA), ledR(GPIOD),
	usart2_gpio(GPIOA);
	/*init + interr front mont
	 * bleu : push pull
	 * reminder zid external cpp bech testa3mel; extern "c" { void EXTIO_IRQHandler(void) {} }
	 */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
stm_basetimer timer10(TIM10);
stm_gpiogr tim2pwmgpio(GPIOA);
stm_pwmtimer  timer2pwm(TIM2);
stm_uart usart02(USART2);
stm_gpiogr adcpins(GPIOA);
stm_adc_group adc01(ADC1,ADC_CHANNEL_1,ADC_CHANNEL_8);
stm_gpiogr    tach_gpio(GPIOB);
FanTachometer myFan(TIM3, TIM_CHANNEL_1,
                    &tach_gpio, GPIO_PIN_4, GPIO_AF2_TIM3);
stm_gpiogr adcpins_pot(GPIOB);

volatile uint16_t tach_period = 16000;  // période TACH en µs

volatile uint16_t LM35=0 , pot=0;
volatile bool sem =0 , degCK =  true ;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);


/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();
	/* Configure the system clock */
	SystemClock_Config();

	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_USART2_CLK_ENABLE();
	__HAL_RCC_ADC1_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_TIM3_CLK_ENABLE();
	__HAL_RCC_TIM2_CLK_ENABLE();
	__HAL_RCC_TIM10_CLK_ENABLE();
	__HAL_RCC_SYSCFG_CLK_ENABLE();

  /* USER CODE END 1 */





  /* USER CODE BEGIN Init */

  /* USER CODE END Init */



  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */

  /* USER CODE BEGIN 2 */
  leds.stm_init(GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15,
		  	    GPIO_MODE_OUTPUT_PP);

  ledR.stm_init(GPIO_PIN_5, GPIO_MODE_OUTPUT_OD);
  button_blue.stm_init(GPIO_PIN_0, GPIO_MODE_IT_RISING, 0, GPIO_NOPULL);
  HAL_NVIC_SetPriority(EXTI0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI0_IRQn);
  tim2pwmgpio.stm_init(GPIO_PIN_5, GPIO_MODE_AF_PP  , GPIO_AF1_TIM2);
 // adc01.enableInterrupt(1);
 // adc01.init();

  myFan.init();
  HAL_NVIC_SetPriority(TIM3_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(TIM3_IRQn);
  myFan.startIT();

timer10.baseinit(1000, 1600);
timer10.basestart();
timer10.basestart_IT();
HAL_NVIC_SetPriority(TIM1_UP_TIM10_IRQn, 0, 0);
HAL_NVIC_EnableIRQ(TIM1_UP_TIM10_IRQn);
timer2pwm.pwminit(16000, 1,TIM_COUNTERMODE_UP, TIM_CHANNEL_1);
timer2pwm.startchannel(TIM_CHANNEL_1);
//usart
usart2_gpio.stm_init(GPIO_PIN_2 | GPIO_PIN_3 , GPIO_MODE_AF_PP , GPIO_AF7_USART2 , GPIO_PULLUP);
usart02.init(9600);
 //adc
adcpins.stm_init(GPIO_PIN_1, GPIO_MODE_ANALOG); //GPIO_PIN_2
adcpins_pot.stm_init(GPIO_PIN_0, GPIO_MODE_ANALOG);
adc01.enableInterrupt(1);
adc01.init();
  /* USER CODE END 2 */


  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
static uint16_t mli = 200;
uint32_t Tm = 0 , Tc = 0 ; //Tmp = 0
char whattosend[20];
  while (1)
  {
	   if(sem)
	   {
		 	 	 //calcul et ffichage sur usart
		 		 if(degCK)
		 		 {
		 			Tm = (uint32_t)LM35 * 165 >> 11;

		 			sprintf( whattosend , "Tm = %ld°C\n\r" , Tm);
		 			usart02.send(whattosend  );

		 			Tc = Tcmin + ((Tcmax - Tcmin) * pot >> 12);

		 			sprintf( whattosend , "Tc = %ld °C\n\r" , Tc);
		 			usart02.send(whattosend  );

		 		     sprintf(whattosend, "TACH= %u us\n\r", tach_period);
		 		     usart02.send((uint8_t*)whattosend, strlen(whattosend));

		 		 }
		 		 else
		 		 {
		 			Tm = (uint32_t)LM35 * 165 >> 11;
		 			char whattosend[32];
		 			sprintf( whattosend , "Tm = %ld °F\n\r" , (Tm * 9) /5 +32);
		 			usart02.send(whattosend  );
		 			Tc = Tcmin + ((Tcmax - Tcmin) * pot >> 12);
		 			sprintf( whattosend , "Tc = %ld °F\n\r" , (Tc * 9) /5 +32);
		 			usart02.send(whattosend  );
		 		     sprintf(whattosend, "TACH= %u us\n\r", tach_period);
		 		     usart02.send((uint8_t*)whattosend, strlen(whattosend));

		 		 }
		 		//calcul et affectation du signal pwm
		 		//if ((mli += 100) >= 1600)   mli=200;
		 		mli = regPID(Tm , Tc);
		 		timer2pwm.setdutycycle(TIM_CHANNEL_1, mli);
		 		sem = 0;
	   }
    /* USER CODE END WHILE */

	  HAL_Delay(1000);


	  /*
	  static uint64_t seconds_counter = 0;
	        seconds_counter++;

	        if (seconds_counter >= 10)
	        {
	            degCK = !degCK;          // Switch units automatically
	            ledR.stm_toggle(GPIO_PIN_5); // Toggle the indicator LED
	            seconds_counter = 0;     // Reset the timer
	        }
	   */
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/* USER CODE BEGIN 4 */
//routine de l'interruption externe num 0
extern "C"
{
void EXTI0_IRQHandler(void)
{
    if(__HAL_GPIO_EXTI_GET_FLAG(GPIO_PIN_0) != RESET)
    {
        //clignoter la led rouge
        ledR.stm_toggle(GPIO_PIN_5);
        degCK = !degCK ;

        // Clear the interrupt flag using standard HAL macro
        __HAL_GPIO_EXTI_CLEAR_FLAG(GPIO_PIN_0);
    }
}
//interruption du timer10
void TIM1_UP_TIM10_IRQHandler(void)
{

	static uint16_t joker = 0X1000;
	if(__HAL_TIM_GET_FLAG(timer10.getHandle(),TIM_FLAG_UPDATE))
	{
		if((joker <<= 1) == 0) joker = 0X1000;
		leds.stm_toggle((GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15) & joker);
		//test du signal pwm

		// amorcage de la conversion de la 1ere chaine
		adc01.startNextConversionIT();
		__HAL_TIM_CLEAR_FLAG(timer10.getHandle(),TIM_FLAG_UPDATE);
	}

}
//interruption ADC
void ADC_IRQHandler(void)   //_HAL_ADC_IRQHandler
{
	static bool cond = 0 ;
	if(__HAL_ADC_GET_FLAG(adc01.getHandle(),ADC_FLAG_EOC))
	{
		  if (!cond)
		{
			 LM35=adc01.getValue();
			 adc01.startNextConversionIT();
			 //valide la cond
			 cond = 1 ;
		}
		  else
		  {
		  //amorcage de la conversion de la 2eme chaine

		  pot=adc01.getValue();
		  cond = 0 ;
		  sem = 1;
		  }
		__HAL_ADC_CLEAR_FLAG(adc01.getHandle(),ADC_FLAG_EOC);
	}
}

//TACH
void TIM3_IRQHandler(void)
{
    if(__HAL_TIM_GET_FLAG(myFan.getHandle(), TIM_FLAG_CC1) == SET)
    {
        /* Lecture du registre CCR (période en µs car 1tick=1µs) */
        tach_period = (uint16_t)myFan.getCaptureValue();

        /* Note 1 : reset compteur → mesure directe au prochain front */
        __HAL_TIM_SET_COUNTER(myFan.getHandle(), 0);

        __HAL_TIM_CLEAR_FLAG(myFan.getHandle(), TIM_FLAG_CC1);
    }
}

}
//uint16_t regPID(uint32_t Tmm , uint32_t Tcc)
//{
//	uint16_t kp = 800;
//	return ((Tmm - Tcc) * kp);
//}

uint16_t regPID(uint32_t Tmm, uint32_t Tcc)
{
    uint16_t kp = 800;

    /* Protection : si Tm <= Tc pas besoin d'accélérer */
    if(Tmm <= Tcc) return 200;            // PWM minimum

    uint32_t result = (Tmm - Tcc) * kp;

    /* Saturation : ne pas dépasser la période PWM */
    if(result > 16000) return 16000;      // PWM maximum

    return (uint16_t)result;
}
/* USER CODE END 4 */

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}


void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  * where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */

  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
