.globl _entry_user_2
_entry_user_2:

        la      sp, user1stack
        li      a0, 4096
        add     sp, sp, a0

        call main2
