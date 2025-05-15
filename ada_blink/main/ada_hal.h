#ifndef _ADA_HAL_H_
#define _ADA_HAL_H_

/* API exported to Ada/SPARK */

void __gnat_last_chance_handler (void);

/* API imported from Ada/SPARK */

extern void Ada_Codeinit(void);

extern void ada_code_exec(void);

#endif /* ! _ADA_HAL_H_ */