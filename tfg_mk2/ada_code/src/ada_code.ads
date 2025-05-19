
with System;
with Interfaces;
with Interfaces.C;

package Ada_Code 
   with Elaborate_Body -- Para elaborar el body justo después de la especificación, inicializando así las variables que tiene después del begin y evitando que el código en C acceda antes a ellas
is


--use type Interfaces.C.int;
--use type Interfaces.Unsigned_8;
use type Interfaces.Integer_64;

t_1 : Interfaces.Integer_64 := 0;
t_1_interval : Interfaces.Integer_64 := 400000;


type general_buffer is array (0 .. 13) of Integer;

type states_e is (NONE, STANDBY, MANUAL, AUTOMATIC);
for states_e'Size use Interfaces.C.int'Size;
for states_e use (NONE => 0, STANDBY => 1, MANUAL => 2, AUTOMATIC => 3);

type servo_states_e is (SERVO_FULL, SERVO_RESTRICTED, SERVO_REDUNDANT);
for servo_states_e'Size use Interfaces.C.int'Size;
for servo_states_e use (SERVO_FULL => 0, SERVO_RESTRICTED => 1, SERVO_REDUNDANT => 2);

type gyro_states_e is (GYRO_NORMAL, GYRO_REDUNDANT);
for gyro_states_e'Size use Interfaces.C.int'Size;
for gyro_states_e use (GYRO_NORMAL => 0, GYRO_REDUNDANT => 1);

-- Variables exportadas a C

prior_state : states_e := NONE
   with Export, Convention => C;
current_state : states_e := STANDBY
   with Export, Convention => C;
servo_state : servo_states_e := SERVO_FULL
   with Export, Convention => C;
gyro_state : gyro_states_e := GYRO_NORMAL
   with Export, Convention => C;

duty_cycle : Integer range 0 .. 600;

mobile_mean : Integer range 0 .. 4600 -- := 3600  -- creo que 4600 era más del máximo observado
   with Export, Convention => C;

servo_bearing : Integer range -100 .. 100
   with Export, Convention => C;

type buffer_mobile_mean_t is array (0 .. 9) of Integer;
buffer_mobile_mean : buffer_mobile_mean_t;-- := (3600, 3600, 3600, 3600, 3600, 3600, 3600, 3600, 3600, 3600);

index10_read : Integer range 0 .. 9;

-- Variables importadas de C

state_change : Boolean
   with Import, Convention => C;

button1_pressed : Boolean
   with Import, Convention => C;

button2_pressed : Boolean
   with Import, Convention => C;

MPU_ADDR : constant Interfaces.Integer_8
   with Import, Convention => C, External_Name => "MPU_ADDR";

I2C_NUM : constant Integer
   with Import, Convention => C, External_Name => "I2C_NUM";

PIN_LED_VERDE : constant Integer
   with Import, Convention => C, External_Name => "PIN_LED_VERDE";

PIN_LED_AMARILLO : constant Integer
   with Import, Convention => C, External_Name => "PIN_LED_AMARILLO";

PIN_LED_ROJO : constant Integer
   with Import, Convention => C, External_Name => "PIN_LED_ROJO";

PIN_I2C_SCL : constant Integer
   with Import, Convention => C, External_Name => "PIN_I2C_SCL";

PIN_I2C_SDA : constant Integer
   with Import, Convention => C, External_Name => "PIN_I2C_SDA";

PIN_SERVO_PWM : constant Integer
   with Import, Convention => C, External_Name => "PIN_SERVO_PWM";

ADC_BUFFER_SIZE : constant Integer
   with Import, Convention => C, External_Name => "ADC_BUFFER_SIZE";

PIN_JOYSTICK_ADC : constant Integer
   with Import, Convention => C, External_Name => "PIN_JOYSTICK_ADC";

-- Funciones auxiliares de C que son llamadas en Ada

procedure ada_esp_log (debug_code : Integer)
   with Import, Convention => C;

function esp_timer_get_time return Interfaces.Integer_64
   with Import, Convention => C;

procedure vTaskDelay (ticks : Interfaces.Unsigned_32)
   with Import, Convention => C, External_Name => "vTaskDelay";

-- LED

procedure gpio_set_level (gpio_num : Integer; level : Boolean)
   with Import, Convention => C;

-- BOTÓN



-- JOYSTICK

function adc1_get_raw(adc_channel_num : Integer) return Integer
   with Import, Convention => C;

function reading_mobile_mean return Integer;

-- SERVO

procedure operate_servo (current_servo_state : servo_states_e);

procedure set_pwm_duty (duty : Integer)
   with Import, Convention => C;

-- MPU

--procedure operate_mpu;

--procedure mpuReadfromReg (register : Integer; read_buffer : general_buffer; length : Integer)
--   with Import, Convention => C;

--procedure mpuWriteReg (register : Interfaces.Unsigned_8 ; data: Interfaces.Unsigned_8)
--   with Import, Convention => C;

-- ESTADOS

procedure process_Standby_state;

procedure process_Manual_state;

--procedure process_Automatic_state;


-- Auxiliary Ada function to be called from C at initialization

procedure ada_auxiliary_init
   with Export, Convention => C, External_Name => "ada_auxiliary_init";

-- Main Ada function to be called from C in loop
procedure ada_code_exec
   with Export, Convention => C, External_Name => "ada_code_exec";

end Ada_Code;
