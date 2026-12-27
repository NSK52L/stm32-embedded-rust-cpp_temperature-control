/* ---------- Lightbox (click or Enter/Space on any .zoom image) ---------- */
const lightbox = document.getElementById('lightbox');
const enlargedImage = document.getElementById('lightbox-img');
const closeButton = document.getElementById('close');
let lastFocus = null;

document.querySelectorAll('main img').forEach((image) => {
  const open = () => {
    lastFocus = image;
    enlargedImage.src = image.src;
    enlargedImage.alt = image.alt;
    lightbox.classList.add('open');
    closeButton.focus();
  };
  image.tabIndex = 0;
  image.setAttribute('role', 'button');
  image.setAttribute('aria-label', 'Enlarge image: ' + image.alt);
  image.addEventListener('click', open);
  image.addEventListener('keydown', (event) => {
    if (event.key === 'Enter' || event.key === ' ') {
      event.preventDefault();
      open();
    }
  });
});

function closeLightbox() {
  lightbox.classList.remove('open');
  enlargedImage.src = '';
  if (lastFocus) lastFocus.focus();
}

closeButton.addEventListener('click', closeLightbox);
lightbox.addEventListener('click', (event) => {
  if (event.target === lightbox) closeLightbox();
});
document.addEventListener('keydown', (event) => {
  if (event.key === 'Escape' && lightbox.classList.contains('open')) closeLightbox();
});

/* ---------- Control-loop diagram: select a block, read its details ---------- */
const LOOP = {
  sensor: {
    tag: 'MEASUREMENT · PA1 · ADC1_IN1',
    title: 'LM35 temperature sensor',
    text: 'The LM35 output is sampled by ADC1 channel 1 on PA1. The firmware converts the raw ADC value into a temperature estimate in degrees Celsius. This measured temperature is the feedback signal of the loop: it is measured again continuously as the fan changes the thermal response.',
    code: 'Tm = (LM35raw × 165) >> 11'
  },
  ref: {
    tag: 'REFERENCE · PB0 · ADC1_IN8',
    title: 'Target-temperature setting',
    text: 'The slide potentiometer wiper is sampled on ADC1 channel 8 (PB0). Its digital value sets the reference temperature Tc over the implemented range of 50 °C to 70 °C.',
    code: 'Tc = 50 + ((20 × POTraw) >> 12)'
  },
  sum: {
    tag: 'CONTROL · ERROR',
    title: 'Error calculation',
    text: 'The firmware compares the measured temperature with the target. Only a positive error (measured temperature above target) raises the fan command; when Tm ≤ Tc the command stays at its minimum.',
    code: 'e = Tm − Tc'
  },
  ctrl: {
    tag: 'CONTROL LAW',
    title: 'Proportional controller',
    text: 'The error is scaled by the proportional gain and bounded by minimum and maximum PWM compare values. The source routine is named reg_pid, but it contains no integral or derivative term, so it is described here as proportional control (P-control).',
    code: 'u = Kp × (Tm − Tc), Kp = 800\n200 ≤ u ≤ 16,000'
  },
  pwm: {
    tag: 'ACTUATION · PA5 · TIM2_CH1',
    title: 'PWM generation',
    text: 'TIM2 channel 1 outputs the PWM signal on PA5 to an external fan driver. The control routine updates CCR1 with the controller output.',
    code: 'PSC = 1 · ARR = 16,000 · approximately 500 Hz\nCCR1 range: 200 … 16,000'
  },
  fan: {
    tag: 'ACTUATION · EXTERNAL POWER STAGE',
    title: 'Fan driver and motor',
    text: 'Increasing the duty cycle increases the average drive applied by the driver and generally increases fan speed. The fan must be powered from an external supply through a motor driver, never directly from a GPIO pin.',
    code: 'Minimum command: 200 counts (about 1.25 % duty cycle)'
  },
  thermal: {
    tag: 'PHYSICAL PROCESS',
    title: 'Thermal response',
    text: 'The fan changes how the temperature evolves, and the LM35 measures the result. This closes the loop. This block is the physical system, not firmware.',
    code: ''
  },
  tach: {
    tag: 'MONITORING · PB4 · TIM3_CH1',
    title: 'Fan tachometer',
    text: 'TIM3 captures rising edges from the tachometer input. With a 1 MHz counter, the captured interval is reported as a period in microseconds. It is an auxiliary observation path: it is not used by the control law and is not converted to RPM.',
    code: '1 µs timer tick · period in µs'
  },
  uart: {
    tag: 'MONITORING · PA2 / PA3 · USART2',
    title: 'UART telemetry',
    text: 'USART2 transmits measured temperature, target temperature, ADC readings, PWM compare value and tachometer period to a serial terminal.',
    code: '9600 baud · 8-N-1'
  }
};
const LOOP_ORDER = ['sensor', 'ref', 'sum', 'ctrl', 'pwm', 'fan', 'thermal', 'tach', 'uart'];
const blocks = document.querySelectorAll('.blk');
let current = 'sensor';

function selectBlock(id) {
  const item = LOOP[id];
  if (!item) return;
  current = id;
  document.getElementById('ld-tag').textContent = item.tag;
  document.getElementById('ld-title').textContent = item.title;
  document.getElementById('ld-text').textContent = item.text;
  document.getElementById('ld-code').textContent = item.code;
  blocks.forEach((block) => block.classList.toggle('active', block.dataset.id === id));
}

blocks.forEach((block) => {
  block.addEventListener('click', () => selectBlock(block.dataset.id));
  block.addEventListener('keydown', (event) => {
    if (event.key === 'Enter' || event.key === ' ') {
      event.preventDefault();
      selectBlock(block.dataset.id);
    }
  });
});
document.getElementById('ld-next').addEventListener('click', () => {
  selectBlock(LOOP_ORDER[(LOOP_ORDER.indexOf(current) + 1) % LOOP_ORDER.length]);
});
selectBlock('sensor');
