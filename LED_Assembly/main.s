.section RESET, "a"
	.word 0x020018000
	.word Reset_Handler

.section .text 
.global Reset_Handler

Reset_Handler:
		MOV R0, #1
		B Reset_Handler
loop: B loop