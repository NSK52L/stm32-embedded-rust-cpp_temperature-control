/*
 * stm_customDriver.hpp
 *
 * Created on: Jan 29, 2026
 * Author: ASUS
 */

#ifndef INC_STM_CUSTOMDRIVER_HPP_
#define INC_STM_CUSTOMDRIVER_HPP_

#include "stm32f4xx_hal.h"
#include <iostream>

// ============================================================================
// GPIO Group Class
// ============================================================================
class stm_gpiogr
{
private:
	GPIO_TypeDef* _port ;
public:
	// const para
	stm_gpiogr(GPIO_TypeDef* port):_port(port)
	{}

	//Methodes

	void stm_init(uint16_t pins,
				  uint32_t mode,
				  uint32_t alternate = 0,
				  uint32_t pull = GPIO_NOPULL,
				  uint32_t speed = GPIO_SPEED_FREQ_MEDIUM);

	void stm_write(uint16_t pins,
				   GPIO_PinState value);

	GPIO_PinState stm_read(uint16_t pin);

	void stm_toggle(uint16_t pins);
};

// ============================================================================
// Base Timer Class
// ============================================================================
class stm_basetimer{
protected:
	TIM_TypeDef* _timer;
	TIM_HandleTypeDef _htim; // On stocke le handle ici
public:
    // Constructeur demandé
	stm_basetimer(TIM_TypeDef* timer) : _timer(timer) {}

	// Méthode de configuration groupée
	    void baseinit(uint32_t period, uint32_t pscal = 0,
	                uint32_t countmode = TIM_COUNTERMODE_UP);

	    // Méthodes de manipulation
	    void basestart(void);
	    void basestop(void);
	    // Contrôle avec Interruptions (IT)
	        void basestart_IT(void);
	        void basestop_IT(void);
	    TIM_HandleTypeDef* getHandle() { return &_htim; }

};

// ============================================================================
// PWM Timer Class (Inherits from Base Timer)
// ============================================================================
class stm_pwmtimer : public stm_basetimer {
public:
    // Le constructeur appelle simplement celui de la base
    stm_pwmtimer(TIM_TypeDef* timer) : stm_basetimer(timer) {}

    // Initialisation spécifique au PWM
    void pwminit(uint32_t period, uint32_t pscal = 1,
    					uint32_t countmode = TIM_COUNTERMODE_UP,uint32_t channel = TIM_CHANNEL_1);

    // Démarrage/Arrêt spécifique au canal
    void startchannel(uint32_t channel);
    void stopchannel(uint32_t channel);

    // Modifier le rapport cyclique (Duty Cycle) à la volée
    void setdutycycle(uint32_t channel, uint32_t pulse);
};

// ============================================================================
// UART Class
// ============================================================================
class stm_uart {
private:
    USART_TypeDef* _uart;
    UART_HandleTypeDef _huart;

public:
    // Constructeur défini directement dans le .hpp
    stm_uart(USART_TypeDef* uart) : _uart(uart) {}

    // Initialisation complète et simple
        void init(uint32_t baudRate,
                  uint32_t wordLength = UART_WORDLENGTH_8B, //8 bites
                  uint32_t stopBits   = UART_STOPBITS_1,
                  uint32_t parity     = UART_PARITY_NONE);

        // Envoi de données (Mode bloquant simple)
        void send(std::string message);
        void send(uint8_t* pData, uint16_t size);

        // Réception de données (Mode bloquant avec timeout)
        HAL_StatusTypeDef receive(uint8_t* pBuffer, uint16_t size, uint32_t timeout = 100);

        // Accesseur
        UART_HandleTypeDef* getHandle() { return &_huart; }
    };

// ============================================================================
// ADC Group Class
// ============================================================================
class stm_adc_group {
private:
	ADC_TypeDef* _adc;
    ADC_HandleTypeDef _hadc= {0};
    uint32_t _channels[2];

public:
    // Constructeur : on définit deux chaînes physiques
    stm_adc_group(ADC_TypeDef* adc, uint32_t ch1, uint32_t ch2):_adc(adc) {
        _hadc.Instance = _adc;
        _channels[0] = ch1;
        _channels[1] = ch2;
    }

    // Initialise l'ADC en mode SCAN + DISCONTINU
    void init();

    // Active l'interruption au niveau du NVIC
    void enableInterrupt(uint32_t priority = 0);

    // Lance UNE conversion (la suivante dans le groupe)
    void startNextConversionIT();

    // Lit la valeur convertie (à appeler dans l'interruption)
    uint32_t getValue();

    // Accesseur pour le handle (nécessaire pour le lien avec HAL)
    ADC_HandleTypeDef* getHandle() { return &_hadc; }
};

// ============================================================================
// Fan Tachometer Class (Inherits from Base Timer)
// ============================================================================
class FanTachometer : public stm_basetimer {
private:
    uint32_t    _channel;      // Canal du timer  (ex: TIM_CHANNEL_1)
    stm_gpiogr* _tach_gpio;    // Pointeur vers objet GPIO existant
    uint16_t    _tach_pin;     // Broche GPIO     (ex: GPIO_PIN_4)
    uint32_t    _af;           // Fonction alternée (ex: GPIO_AF2_TIM3)

public:
    /* --- QUESTION 1 : Constructeur ---
     * Reçoit le timer, le canal, un pointeur vers un objet
     * stm_gpiogr déjà déclaré, la pin et la fonction AF        */
    FanTachometer(TIM_TypeDef* timer,
                  uint32_t     channel,
                  stm_gpiogr* gpio,
                  uint16_t     pin,
                  uint32_t     af)
        : stm_basetimer(timer),
          _channel(channel),
          _tach_gpio(gpio),
          _tach_pin(pin),
          _af(af)
    {}

    /* init() ---
     * Configure GPIO en entrée pull-up (collecteur ouvert)
     * et timer en mode Input Capture sur front montant          */
    void init();

    /* startIT() ---
     * Active l'interruption de capture et lance le timer        */
    void startIT();

    /*getCaptureValue() ---
     * Lit le registre CCR directement (appelé dans l'IT)        */
     uint32_t getCaptureValue() {
        return HAL_TIM_ReadCapturedValue(&_htim, _channel);
    }
};

#endif /* INC_STM_CUSTOMDRIVER_HPP_ */
