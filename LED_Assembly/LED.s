.section RESET, "a"
	.word 0x020018000
	.word Reset_Handler

.section .text 
.global Reset_Handler

.EQU RCC_BASE, 0X40023800
.EQU GPIOA_BASE, 0X40020000

.thumb_func
Reset_Handler:
		
		@打开RCC时钟
		LDR R0, =RCC_BASE @取址
		MOV R1, #1	@取掩码
		LDR R2, [R0, #0X30] @取操作数
		ORR R2, R2, R1 @最后一位置1
		STR R2, [R0, #0X30]  @回写
		
		@配置GPIOA_MODER
		LDR R0, =GPIOA_BASE 
		LDR R1, [R0, #0x00] @取原值
		
		MOV R2, #3
		LSL R2, R2, #10  
		BIC R1, R1, R2 		@清除Bit10，Bit11
		
		MOV R2, #1
		LSL R2, R2, #10
		ORR R1, R1, R2		@Bit11:10置01
		
		STR R1, [R0, #0x00]
		
		@GPIO_OTYPEG，默认就是推挽输出，无需配置
		
		@GPIO_OSPEEDG, 默认低速，无需配置
		
		@GPIO_PUPDR
		LDR R0, =GPIOA_BASE 
		LDR R1, [R0, #0x0C] @取原值
		
		MOV R2, #3
		LSL R2, R2, #10  
		BIC R1, R1, R2 		@清除Bit10，Bit11
		
		MOV R2, #2
		LSL R2, R2, #10
		ORR R1, R1, R2		@Bit11:10置10
		
		STR R1, [R0, #0x0C]
		
		@GPIO_BSRR,直接位操作，所以可以整体写入,不需要读原值
		LDR R0, =GPIOA_BASE 

		MOV R2, #1
		LSL R2, R2, #5

		STR R2, [R0, #0x18]
	
		B main_loop
	
main_loop:
		@灭灯
		LDR R0, =GPIOA_BASE 
		MOV R2, #1
		LSL R2, R2, #21
		STR R2, [R0, #0x18]
		
		LDR R5, =0X100000
		BL delay
		
		@点灯
		LDR R0, =GPIOA_BASE 
		MOV R2, #1
		LSL R2, R2, #5
		STR R2, [R0, #0x18]
		
		LDR R5, =0X100000
		BL delay

		B main_loop
		
delay:
	SUBS R5, R5, #1
	BNE delay
	BX LR
	