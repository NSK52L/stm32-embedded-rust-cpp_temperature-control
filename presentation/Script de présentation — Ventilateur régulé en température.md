# Script de présentation — Ventilateur régulé en température

Présentation en français, environ 20 minutes (15 diapos). Les mots techniques restent en anglais (flag, main loop, interrupt, duty cycle, timer, HAL, PAC…). Le même texte est dans les notes du diaporama.

## Diapo 1 — Titre (≈ 30 s)

Bonjour. Notre projet est un ventilateur régulé en température, construit autour de la carte STM32F411E-Discovery. Vous connaissez déjà la maquette, donc nous n’allons pas la présenter en détail. Aujourd’hui, nous voulons vous montrer deux choses. Un : que nous comprenons comment le système fonctionne, du capteur jusqu’à la sortie PWM. Deux : que nous comprenons les différences entre nos deux versions du firmware, l’une en C++ avec le HAL de STM32, l’autre en Embedded Rust avec le PAC. La version Rust est un portage de la logique C++.

## Diapo 2 — Le système en boucle fermée (≈ 1 min 30)

Voici le système sous forme de boucle fermée. En haut, de gauche à droite : la consigne vient du potentiomètre, sur PB0. On la compare à la température mesurée : c’est le bloc Σ, qui calcule l’erreur e égale à Tm moins Tc. Le régulateur est proportionnel, avec Kp égal à 800. Sa sortie donne la valeur de compare du timer TIM2, donc le PWM sur PA5. Ce PWM commande le ventilateur à travers un étage de puissance externe. Le flux d’air change la température. Le capteur LM35, sur PA1, mesure cette température, et le retour ferme la boucle : c’est la ligne en pointillés. En bas, il y a un chemin séparé : le tachymètre et la télémétrie UART. Il sert seulement à observer. Il n’est pas utilisé par la loi de commande.

## Diapo 3 — Un cycle de commande (≈ 1 min 30)

Voici un cycle de commande, étape par étape. Étape 1 : le timer TIM10 déclenche un interrupt environ dix fois par seconde, donc toutes les 100 millisecondes. Son handler lance la conversion ADC numéro 1 et change une LED. Étape 2 : l’ADC convertit le canal 1, le LM35. Une conversion dure environ 6,75 microsecondes. À la fin, un interrupt stocke la valeur et lance la conversion numéro 2. Étape 3 : l’ADC convertit le canal 8, le potentiomètre. Le deuxième interrupt stocke la valeur et lève un flag : la paire est prête. Étape 4 : la main loop voit le flag. Elle calcule Tm, Tc, l’erreur, puis la valeur de compare, et l’écrit dans CCR1. Étape 5 : TIM2 applique la nouvelle valeur au prochain cycle PWM. Étape 6 : le ventilateur change la température, et le LM35 la mesurera au tick suivant. En parallèle, trois choses tournent : la capture du tachymètre avec TIM3, le bouton avec EXTI0, et l’envoi des mesures par UART.

## Diapo 4 — Des valeurs ADC aux degrés (≈ 1 min 30)

Ici, nous expliquons comment on passe des valeurs de l’ADC aux degrés. Le LM35 donne 10 millivolts par degré. L’ADC a 12 bits avec une référence de 3,3 volts. Donc un point ADC vaut environ 0,0806 degré. Or 165 divisé par 2048 vaut aussi 0,0806. Alors on calcule Tm égale raw fois 165, décalé de 11 bits vers la droite. On évite ainsi la virgule flottante et la division. Par exemple : raw 500 donne 82 500, puis 40 degrés. Pour la consigne, le potentiomètre est lu avec le même ADC. On calcule Tc égale 50 plus 20 fois pot, décalé de 12 bits. Exemple : pot 2048 donne 60 degrés. Comme le résultat est tronqué, la résolution est de 1 degré, et la cible va de 50 à 69 degrés.

## Diapo 5 — La loi de commande et le timer (≈ 2 min)

Maintenant, la loi de commande. Elle est proportionnelle seulement. Si Tm est inférieur ou égal à Tc, la valeur de compare est 200, le minimum. Sinon, compare égale l’erreur fois 800, limitée à 16 000. Le graphique montre cette fonction. Pour comprendre ces nombres, regardons le timer. L’horloge est de 16 MHz. Avec PSC égal à 1, le timer tourne à 8 MHz. Avec ARR égal à 16 000, la fréquence PWM est d’environ 500 Hz, soit une période de 2 millisecondes. Le duty cycle est CCR1 divisé par ARR. Donc 1 degré d’erreur égale 800 points, soit 5 pour cent. 7 degrés donnent 35 pour cent, 14 degrés donnent 70 pour cent, et à partir de 20 degrés, on sature à 100 pour cent. En dessous de la cible, le ventilateur n’est pas coupé : il reste à 1,25 pour cent. Dans le code, la fonction s’appelle regPID, mais elle n’a ni terme intégral ni terme dérivé. C’est donc bien une commande P.

## Diapo 6 — Captures : minimum, 5 % et 35 % (≈ 45 s)

Voici les captures de l’oscilloscope, qui confirment cette loi. Chaque capture correspond à une valeur de compare. Au minimum, CCR1 vaut 200 : l’impulsion est très étroite. À 5 pour cent, l’erreur est d’environ 1 degré. À 35 pour cent, elle est d’environ 7 degrés. Regardez bien : la période ne change pas, elle reste à 2 millisecondes. Seule la largeur de l’impulsion change.

## Diapo 7 — Captures : 70 % et 100 % (≈ 45 s)

Même chose pour 70 pour cent, environ 14 degrés d’erreur, et pour 100 pour cent, à partir de 20 degrés d’erreur. À 100 pour cent, la sortie reste à l’état haut pendant toute la période : c’est la saturation de la loi. Attention : ces captures prouvent l’étage PWM, mais elles ne mesurent pas la vitesse réelle du ventilateur. Pour la vitesse, nous utilisons le tachymètre, de façon séparée.

## Diapo 8 — Cinq sources d’interrupt et une main loop (≈ 1 min 30)

Passons au firmware. Les deux versions ont la même architecture : cinq sources d’interrupt et une main loop. SysTick compte les millisecondes. TIM10 déclenche l’acquisition environ dix fois par seconde. L’ADC génère un interrupt après chaque canal. TIM3 capture les fronts du tachymètre. EXTI0 gère le bouton. Dans le tableau, vous voyez le nom du handler dans chaque langage. En C++, ce sont des fonctions extern “C”, avec les noms de la vector table. En Rust, l’attribut interrupt vérifie le nom à la compilation. Les interrupts font le travail rapide. La main loop utilise les résultats : elle calcule, écrit CCR1 et envoie le rapport sur l’UART. L’horloge est la HSI à 16 MHz, sans PLL, et l’ADC tourne à 4 MHz.

## Diapo 9 — C++ : nos propres classes (≈ 1 min 30)

Voici la version C++. Nous avons créé nos propres classes au-dessus du HAL de STM32. La classe stm\_basetimer gère un timer. Les classes stm\_pwmtimer et FanTachometer en héritent : l’une pour le PWM, l’autre pour la capture du tachymètre. Nous avons aussi stm\_gpiogr pour les GPIO, stm\_adc\_group pour l’ADC avec ses deux canaux, et stm\_uart pour la liaison série. À droite, vous voyez main.cpp : on déclare les objets, puis on appelle leurs méthodes. Les handlers d’interrupt sont en extern “C” pour que leurs noms correspondent à la vector table. Les données partagées avec les interrupts sont déclarées volatile.

## Diapo 10 — Rust : au niveau des registres (≈ 1 min 30)

Voici la version Rust. Ici, il n’y a pas de HAL : tout est configuré au niveau des registres avec le PAC. À gauche, vous voyez les douze étapes de main(), dans l’ordre : horloge, SysTick, GPIO, ADC, TIM10, TIM2 en PWM, TIM3 en capture, USART2, EXTI, NVIC, puis la main loop. Cela représente environ 600 lignes de configuration. À droite, l’état partagé : des atomics pour les flags et les valeurs, et un Mutex avec section critique pour le périphérique GPIOD. Le flag SEM est publié avec Release et lu avec Acquire. Le code est no\_std et no\_main : il n’y a pas d’OS. Le mot unsafe reste nécessaire pour écrire les bits bruts et pour accéder aux périphériques dans les ISR.

## Diapo 11 — Comparaison de code : l’ADC (≈ 1 min 30)

Comparons maintenant le même travail dans les deux codes. D’abord l’ADC. Les deux versions utilisent le même principe : mode scan et discontinu, donc un canal par déclenchement, et un interrupt à la fin de chaque conversion. En C++, la configuration tient en quelques champs du HAL. En Rust, ce sont les bits SCAN, DISCEN et EOCIE dans CR1, puis les registres SQR pour l’ordre des canaux, et SMPR2 pour le temps d’échantillonnage. Dans l’interrupt, la logique est identique : un flag de phase alterne entre le LM35 et le potentiomètre. Au deuxième passage, on lève le flag que la main loop attend. La différence, c’est la visibilité : le HAL cache les bits, en Rust nous les réglons nous-mêmes.

## Diapo 12 — Comparaison de code : le PWM (≈ 1 min 30)

Deuxième comparaison : la génération du PWM. Les paramètres sont identiques : PSC égal à 1, ARR égal à 16 000, PWM mode 1, actif à l’état haut. En C++, pwminit appelle le HAL, puis startchannel démarre la sortie, et setdutycycle écrit la valeur de compare. En Rust, nous écrivons les registres : PSC et ARR, puis CCMR1 avec OC1M égal à 110 pour le PWM mode 1 et OC1PE pour le préchargement, puis CCER pour activer la sortie, et CR1 pour démarrer le compteur. En bas, vous voyez la correspondance : ConfigChannel écrit CCMR1, PWM\_Start active CC1E et CEN, et SET\_COMPARE écrit CCR1. Les deux versions font donc la même chose dans le hardware.

## Diapo 13 — Ce qui diffère entre les deux firmwares (≈ 2 min)

Ce tableau résume les vraies différences entre nos deux firmwares. Première différence : la main loop. En C++, on teste le flag puis on attend avec HAL\_Delay de 1000 : le PWM est mis à jour environ une fois par seconde. En Rust, on dort avec WFI et on met à jour dès que la paire ADC est prête, environ dix fois par seconde. Deuxième : les données partagées, en volatile en C++ et en atomics avec un Mutex en Rust. Troisième : le bouton. En C++, il réagit au front montant. En Rust, aux deux fronts, avec un appui minimum de 30 millisecondes. Quatrième : le tachymètre. En C++, on remet le compteur à zéro à chaque capture. En Rust, le compteur tourne librement et on fait la différence entre deux captures. Cinquième : le rapport UART, plus complet en Rust. Sixième : l’horloge et le build : CubeMX et CubeIDE d’un côté, registres RCC et cargo avec probe-rs de l’autre. Les constantes restent les mêmes : Kp égal à 800, PWM à 500 Hz, tick du tachymètre à 1 microseconde.

## Diapo 14 — Bilan : ce que nous avons appris (≈ 1 min 30)

Pour conclure sur la comparaison. Avec C++ et le HAL, nous avons démarré vite : CubeMX génère l’horloge et les vecteurs, et nos classes sont lisibles et réutilisables. Mais le HAL cache ce que fait le hardware, donc nous avons vérifié dans le reference manual. De plus, volatile ne garantit ni l’atomicité ni l’ordre. Avec Rust et le PAC, chaque écriture de registre est explicite : cela nous a forcés à comprendre chaque périphérique. Le compilateur aide aussi : il vérifie les noms des ISR, et il oblige à protéger l’état partagé. En contrepartie, le code d’initialisation est long, et unsafe reste nécessaire. En résumé, le comportement du hardware est le même. Le compromis est entre la rapidité de développement et la réutilisation d’un côté, et le contrôle explicite avec des vérifications à la compilation de l’autre.

**Si on vous pose la question sur les priorités d’interrupt :** dans le code Rust, nous écrivons les valeurs brutes 0, 1 et 2. Mais le STM32F4 n’utilise que les 4 bits de poids fort pour la priorité. Il faudrait donc décaler de 4 bits pour avoir des priorités vraiment différentes. Ici, les handlers sont courts, donc le comportement n’est pas affecté.

## Diapo 15 — Limites et perspectives (≈ 1 min 30)

Pour terminer. Notre système est une boucle fermée qui fonctionne : LM35, commande P, PWM, ventilateur. Nous l’avons vérifiée avec l’oscilloscope et avec la télémétrie UART. Nous l’avons implémentée deux fois, et nous pouvons suivre chaque signal du capteur jusqu’à la broche PWM dans les deux versions. Nous connaissons aussi les limites : la commande P laisse un écart permanent au-dessus de la cible ; la température a une résolution de 1 degré ; le tachymètre donne une période, pas des RPM ; et la version C++ met à jour le PWM seulement une fois par seconde. Pour améliorer : ajouter un terme intégral avec anti-windup, passer à une résolution de 0,1 degré, calculer les RPM, et utiliser l’UART avec interrupt ou DMA. Les vidéos de démonstration sont dans le dossier media/videos. Merci de votre attention. Nous sommes prêts pour vos questions.
