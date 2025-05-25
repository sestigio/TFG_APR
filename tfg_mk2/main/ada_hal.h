#ifndef _ADA_HAL_H_
#define _ADA_HAL_H_

/* API exported to Ada/SPARK */

void __gnat_last_chance_handler (void);


/* API imported from Ada/SPARK */

/*  
typedef enum {
    NONE = 0,           // ningún estado, valor empleado por prior_state en el setup
    STANDBY = 1,        // inicio del sistema, sin salidas activas, a la espera de activación por botón
    MANUAL = 2, // sistema con operación manual mediante joystick
    AUTO = 3,   // sistema con operación automática para mantener avión horizontal
} states_e;

typedef enum {
    SERVO_FULL = 0,
    SERVO_RESTRICTED = 1,
    SERVO_REDUNDANT = 2,
} servo_states_e;

typedef enum {
    GYRO_NORMAL = 0,
    GYRO_REDUNDANT = 1,
} gyro_states_e;
*/

extern int current_state;
extern int prior_state;
extern int servo_state;
extern int gyro_state;

extern int mobile_mean;
extern int servo_bearing;

extern void mpuReadfromReg(void);

extern void mpuWriteReg(void);

extern void inaReadfromReg(void);

extern void inaWriteReg(void);

extern void Ada_Codeinit(void);

extern void ada_auxiliary_init(void);

extern void ada_code_exec(void);

#endif /* ! _ADA_HAL_H_ */