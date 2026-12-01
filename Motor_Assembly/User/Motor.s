
;=================1.数据定义=====================
Stack_Size		EQU		0X400	;分配1KB栈空间
TIM1_BASE_ADD	EQU		0X40010000
GPIOA_BASE_ADD	EQU		0X40020000
RCC_BASE_ADD	EQU		0X40023800
GPIOC_BASE_ADD	EQU		0X40020800
;=================2.开辟栈空间=======================

				AREA	STACK, DATA, NOINIT, READWRITE, ALIGN=3
StackMem		SPACE	Stack_Size
__initial_sp			;栈顶地址

;=================3.声明向量表=======================
				AREA	RESET, DATA, READONLY, ALIGN=3
				EXPORT	__Vectors
__Vectors
				DCD		__initial_sp
				DCD		Reset_Handler


;=================4.程序入口=======================
				AREA	Motor, CODE, READONLY
				THUMB
				ENTRY
				;EXPORT	Reset_Handler
				;EXPORT	__main
				
Reset_Handler	PROC
				B		__main
				ENDP

;=================5.主函数=======================
__main			PROC
				BL	Motor_Init
				BL  Key_Init
					
					
Main_Loop	
				;读取GPIOC_IDR
				LDR R0, =GPIOC_BASE_ADD
				LDR R1, [R0, #0X10]	;GPIO_IDR0
				TST R1, #0X2000
				BNE Main_Loop		;PC13高电平，按键未按下

				;第一次检测到按下，进入延时
				BL	Delay

				;第二次检测，读取GPIOC_IDR
				LDR R0, =GPIOC_BASE_ADD
				LDR R1, [R0, #0X10]	;GPIO_IDR0
				TST R1, #0X2000
				BNE Main_Loop		;第二次检测为高电平，本次按键抖动
				
				LDR R0, =TIM1_BASE_ADD
				LDR	R1, [R0, #0X34]
				ADD R1, R1, #100
				STR R1, [R0, #0X34] ;TIM1_CCR1

Wait_Release  	;检测到一次有效按下后，等待松开按钮；
				;读取GPIOC_IDR
				LDR R0, =GPIOC_BASE_ADD
				LDR R1, [R0, #0X10]	;GPIO_IDR0
				TST R1, #0X2000
				BEQ Wait_Release		;按键仍按下，等待松开

				B	Main_Loop
				
				ENDP

;=================6.Motor_Init初始化函数=======================
Motor_Init		PROC
					
				;1.开启GPIOA和TIM1的RCC
				LDR R0, =RCC_BASE_ADD
				LDR R1, [R0, #0X30]	;读RCC_AHB1ENR
				ORR	R1, R1, #1		;改GPIOAEN为1
				STR R1, [R0, #0X30]	;写回RCC_AHB1ENR
				
				LDR R1, [R0, #0X44]	;读RCC_APB2ENR
				ORR	R1, R1, #1		;改TIM1EN为1
				STR R1, [R0, #0X44]	;写回RCC_APB2ENR
				
				;2.配置PA8，复用推挽输出，中速01，无上下拉
				LDR R0, =GPIOA_BASE_ADD
				LDR R1, [R0, #0X00]	;GPIO_MODER
				BIC R1, #0X30000
				ORR R1, R1, #0X20000
				STR R1, [R0, #0X00]
				
				LDR R1, [R0, #0X04]	;GPIO_OTYPER
				BIC R1, #0X00000100		
				STR R1, [R0, #0X04]	
				
				LDR R1, [R0, #0X08]	;GPIO_OSPEEDR
				BIC R1, #0X30000	
				ORR R1, R1, #0X00010000
				STR R1, [R0, #0X08]	
				
				LDR R1, [R0, #0X0C]	;GPIO_PUPDR
				BIC R1, #0X30000	
				STR R1, [R0, #0X0C]	
				
				LDR R1, [R0, #0X24]	;GPIO_AFRH
				BIC R1, #0XF	
				ORR R1, R1, #0X00000001
				STR R1, [R0, #0X24]	
				
				;3.配置TIM1为上计数、边沿对齐、允许更新事件；CH1输出比较、PWM1；ARR+1=20000;PSC+1=16; CCR1 = 1100
				LDR R0, =TIM1_BASE_ADD
				
				LDR R1, [R0, #0X00]	;TIM_1CR1，暂不开启计数
				ORR R1, R1, #0X80
				STR R1, [R0, #0X00]
				
				LDR R1, =15
				STR R1, [R0, #0X28]	;TIM1_PSC
				
				LDR R1, =19999
				STR R1, [R0, #0X2C]	;TIM1_ARR
				
				LDR R1, =1100
				STR R1, [R0, #0X34] ;TIM1_CCR1
				
				LDR R1, [R0, #0X18] ;TIM1_CCMR1
				BIC R1, R1, #0X7B
				ORR R1, R1, #0X68
				STR R1, [R0, #0X18]
				
				LDR R1, [R0, #0X20] ;TIM1_CCER
				ORR R1, R1, #1
				STR R1, [R0, #0X20]
				
				;手动产生一次更新事件
				MOV R1, #1		;TIM1_EGR
				STR R1, [R0, #0X14]
				
				;开启主输出
				LDR R1, [R0, #0X44] ;TIM1_BDTR
				ORR R1, R1, #0X8000
				STR R1, [R0, #0X44]
				
				;开启计数
				LDR R1, [R0, #0X00]	;TIM_1CR1，开启计数
				ORR R1, R1, #1
				STR R1, [R0, #0X00]
				
				BX 	LR
				ENDP

;=================7.Key_Init初始化函数=======================
Key_Init		PROC
				
				;配置PC13为浮空输入
				LDR R0, =RCC_BASE_ADD
				LDR R1, [R0, #0X30]		;读RCC_AHB1ENR
				ORR	R1, R1, #0X04		;改GPIOCEN为1
				STR R1, [R0, #0X30]		;写回RCC_AHB1ENR
				
				LDR R0, =GPIOC_BASE_ADD
				LDR R1, [R0, #0X00]	;GPIO_MODER
				BIC R1, #0X0C000000
				STR R1, [R0, #0X00]
				
				LDR R1, [R0, #0X0C]	;GPIO_PUPDR
				BIC R1, #0XC000000
				STR R1, [R0, #0X0C]

				BX	LR
				ENDP
					
;=================8.Delay延时函数=======================
Delay			PROC
				LDR R2, =160000		;粗略延时10ms

Delay_Loop		SUBS R2, R2, #1
				BNE	Delay_Loop
				BX	LR
				
				ENDP
				
				
				ALIGN
				END
