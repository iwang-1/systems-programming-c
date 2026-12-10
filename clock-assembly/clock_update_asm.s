.text
.global  set_tod_from_ports
        
set_tod_from_ports:
         movl  CLOCK_TIME_PORT(%rip), %ecx

        cmpl $0,%ecx        #if less than 0                               
        jl .ERROR1
        cmpl $1382400,%ecx #if more than 1382400
        jg .ERROR1
        
        movl %ecx,%eax    # eax is temp
        andl $0b1111,%eax   #only takes 4th bit
        movl $0,%ebx       # ebx is carry bit
        cmpl $8,%eax
        jg .CARRY

        .AFTER:
        sarl $4,%ecx     #shift clock
        addL %ebx,%ecx    # adds ebx to ecx 

        movl %ecx, 0(%rdi) #sets total day secs
        movb $1,10(%rdi)   #sets am/pm
        
        
        
        movl %ecx,%eax
        movl $3600,%r8d    #moves 3600 to r8d for division
        cqto               # div prep
        idivl %r8d
        movw %ax,8(%rdi) #stores hours
        movl %edx,%ecx  #new val of temp

        movw $12,%r8w       # moves 12 into r8w
        cmpw 8(%rdi),%r8w
        jle .PM             #if hours is more than 12
        .AFTER2:

        movw $0,%r8w
        cmpw 8(%rdi),%r8w    
        je .ZERO            #if hours is 0
        .AFTER3:

        movl %ecx,%eax     #puts ecx to be divided
        movl $60,%r8d      #moves 60 into r8d for div
        cqto               # div prep
        idivl %r8d
        movw %ax, 6(%rdi)   #moves the remainder to minutes
        movw %dx,4(%rdi)    #moves the answer to seconds

        movl $0,%eax  #returns 0
        ret

        .ZERO:
           movw $12,8(%rdi)  #if the hour is 0, make it 12
           jmp .AFTER3

        .PM:
        
           movw 8(%rdi),%ax   #moves hours to ax
           cqto               # div prep
           idivw %r8w
           movw %dx,8(%rdi)   
           incB 10(%rdi)
           jmp .AFTER2
        .CARRY:
            movl $1,%ebx     #if we need top carry
            jmp .AFTER
        .ERROR1:
            movl $1,%eax   #if there is a error return 1
            ret
        

.data
	
my_int:                         # declare location an single int
        .int 1234               # value 1234

other_int:                      # declare another accessible via name 'other_int'
        .int 0b0101             # binary value as per C '0b' convention

my_array:                       # declare multiple ints sequentially starting at location
        .int 0b1110111                # 'my_array' for an array. Each are spaced 4 bytes from the
        .int 0b0100100            # next and can be given values using the same prefixes as 
        .int 0b1011101            # are understood by gcc.
        .int 0b1101101
        .int 0b0101110
        .int 0b1101011
        .int 0b1111011
        .int 0b0100101
        .int 0b1111111
        .int 0b1101111

.text
.global  set_display_from_tod

set_display_from_tod:
        movq %rdx,%rcx #uses to store pointer
        

        movq %rsi, %rax # ampm check
        shrq $16,%rax   #shift 16 bits
        movb %al, %r8b   #moves ampm to r8b
        cmpb $1, %r8b    #if it's less than 1 give an error
        jl .ERROR1
        cmpb $2, %r8b   # if its less than 2 give an error
        jg .ERROR1

        movq %rsi, %rax # hours check
        movw %ax,%r9w    #moves hours to r9w
        cmpw $1,%r9w    #if the hours is less than 1
        jl .ERROR1
        cmpw $12,%r9w   #if more than 12
        jg .ERROR1
        
        
        movq %rdi, %rax   #min check
        shrq $48,%rax     # shifts 48 bits over
        movw %ax, %r10w   # moves the minutes iinto r10
        cmpw $0,%r10w
        jl .ERROR1        #gives error if less than 0
        cmpw $60,%r10w
        jge .ERROR1      #gives error if more than 60

        movq %rdi, %rax  #sec check
        shrq $32,%rax    #shifted by 32
        movw %ax, %r11w  #secs check
        cmpw $0,%r11w    
        jl .ERROR1       #if less than 0
        cmpw $60,%r11w
        jge .ERROR1      #if greater than 60
        
        
        movl $0, (%rcx) #sets pointer value to 0
        cmpb $1, %r8b   #if am
        je .SETAM

        movl $1,%eax #sets to pm
        sall $29,%eax
        orl %eax,(%rcx)

        .AFTER5:
        cmpw $10,%r9w # checks if we need to add a 1
        jge .SET1
        .AFTER6:

        
        movl %r9d,%eax     # adds hours to display
        movl $10,%r9d
        cwtl               # div prep
        cltq
        cqto               
        idivl %r9d        # divides hours by 10
        leaq my_array(%rip),%rax
        movl (%rax, %rdx, 4), %eax
        sall $14,%eax
        orl %eax,(%rcx)
        

        movl %r10d,%eax    # adds tens minute to display
        movl $10,%r10d
        cwtl
        cltq
        cqto                 # div prep
        idivl %r10d        # divides mins by 10
        movq %rax, %r10
        leaq my_array(%rip),%rax   #loads the array
        movl (%rax, %rdx, 4), %eax
        orl %eax,(%rcx)

        leaq my_array(%rip),%rax     # adds minutes to display
        movl (%rax, %r10, 4), %eax
        sall $7,%eax
        orl %eax,(%rcx)

        movl $0,%eax #returns 0
        ret
        

        .SET1:   #sets a 1 
        leaq my_array(%rip),%rax  #loads the array
        movl 4(%rax), %eax
        sall $21,%eax
        orl %eax,(%rcx)
        jmp .AFTER6

        .SETAM:   #sets to am 
        movl $1,%eax
        sall $28,%eax
        orl %eax, (%rcx)
        jmp .AFTER5

        
        
.text
.global clock_update
        
clock_update:
	subq $24,%rsp      # adds 24 bits to the stack
        
        leaq  (%rsp), %rdi
        call set_tod_from_ports
        cmpl $1,%eax         #if error from function return
        je .ERROR2
        
        movq 0(%rsp),%rdi     #moves the struct into rdi
        movq 8(%rsp),%rsi     #moves the struct into rsi
        leaq CLOCK_DISPLAY_PORT(%rip), %rdx   #puts clock_display_port into rdx
        call set_display_from_tod
        cmpl $1,%eax  #if error end
        je .ERROR2

        addq $24,%rsp #moves pointer back
        movl $0,%eax 
        ret

        .ERROR2:
        addq $24,%rsp #moves pointer back
        movl $1,%eax 
        ret
