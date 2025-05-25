package body Ada_Code is

   -- FUNCIONES DE BOTÓN

   -- FUNCIONES DE JOYSTICK

   function reading_mobile_mean return Integer is

      averaged_reading, new_reading, index10_write : Integer;
   begin
      new_reading := adc1_get_raw (PIN_JOYSTICK_ADC);
      averaged_reading :=
        mobile_mean
        + ((new_reading - buffer_mobile_mean (index10_read))
           / ADC_BUFFER_SIZE);

      index10_write := index10_read;
      buffer_mobile_mean (index10_write) := new_reading;
      index10_read := (index10_read + 1) mod 10;

      return averaged_reading;

   end reading_mobile_mean;

   -- FUNCIONES DE SERVO

   procedure operate_servo (current_servo_state : servo_states_e) is

      max_duty_cycle : constant Integer := 490;
      min_duty_cycle : constant Integer := 110;

      max_mean_reading : constant Integer := 3500; -- 
      min_mean_reading : constant Integer :=
        700; -- correspondiente a 120 grados del potenciometro (2/5 del arco de 300 grados)desde el tope max
      -- 4092 - 1637 = 2455; (4092+2455)/2 = 3274; 4092-3274=818

      duty_cycle_half_difference   : constant Integer :=
        (max_duty_cycle - min_duty_cycle) / 2;
      duty_cycle_mean              : constant Integer :=
        (max_duty_cycle + min_duty_cycle) / 2;
      mean_reading_half_difference : constant Integer :=
        (max_mean_reading - min_mean_reading) / 2;
      mean_reading_mean            : constant Integer :=
        (max_mean_reading + min_mean_reading) / 2;

      duty_cycle_limit_correction : Integer;

   begin

      mobile_mean := reading_mobile_mean;
      if mobile_mean > max_mean_reading then
         mobile_mean := max_mean_reading;
      elsif mobile_mean < min_mean_reading then
         mobile_mean := min_mean_reading;
      end if;

      if (current_servo_state = SERVO_RESTRICTED) then
         duty_cycle_limit_correction :=
           95; -- 190 corresponde a una limitación de 45 º de servo

      else
         duty_cycle_limit_correction := 0;
      end if;

      ada_esp_log (102); -- Mostrar nueva media móvil
      duty_cycle :=
        ((mobile_mean - mean_reading_mean)
         * (duty_cycle_half_difference - duty_cycle_limit_correction))
        / mean_reading_half_difference
        + duty_cycle_mean; -- 120 grados (rango de mov del palillo) es al rango total del pot lo que 1636 a 4096

      set_pwm_duty (duty_cycle);
      --servo_bearing := (mobile_mean-1636-1227) * 90 / 1227; -- 2454/2 = 1227
      servo_bearing :=
        (duty_cycle - duty_cycle_mean) * 90 / duty_cycle_half_difference;
      ada_esp_log (103); -- Mostrar ángulo del servo

   end operate_servo;

   -- FUNCIONES DE MPU

   procedure mpuReadfromReg (mpu_register : UByte_t; read_data : in out UByte_buffer_t; read_data_length : UByte_t) is
   
      register_array : constant UByte_buffer_t := (1 => mpu_register);

   begin

      i2c_master_write_read_device (i2c_num => I2C_NUM, 
         slave_addr => MPU_ADDR, 
         write_array => register_array, 
         write_length => 1, 
         read_array => read_data, 
         read_length => read_data_length, 
         ticks_to_wait => 2000);

   end mpuReadfromReg;

   procedure mpuWriteReg (mpu_register : UByte_t; write_data : in UByte_t) is
   
      write_buffer : UByte_buffer_t (1 .. 2);  -- writeBuf[len+1];

   begin
      
      write_buffer(1) := mpu_register;
      write_buffer(2) := write_data;
      i2c_master_write_to_device (i2c_num => I2C_NUM, 
         slave_addr => MPU_ADDR, 
         write_array => write_buffer, 
         write_length => 2, 
         ticks_to_wait => 1000);

   end mpuWriteReg;

   function process_mpu_Word
     (input_buffer : in UByte_buffer_t; LSB_in : UByte_t; MSB_in : UByte_t)
      return Word_t
   is

      temp_buffer : UByte_buffer_t (1 .. 2);

   begin

      temp_buffer (2) := input_buffer (LSB_in);
      temp_buffer (1) := input_buffer (MSB_in);

      -- Direct conversion from the array to Unsigned_16
      return To_Word (temp_buffer);

   end process_mpu_Word;

   procedure operate_mpu is

      read_buffer : UByte_buffer_t (1 .. 14);

      raw_x_acceleration, raw_y_acceleration, raw_z_acceleration : Word_t;
      raw_temperature                                            : Word_t;
      raw_x_angular_acceleration, raw_y_angular_acceleration, raw_z_angular_acceleration : 
        Word_t;

      x_acceleration, y_acceleration, z_acceleration                         :
        Float;
      temperature                                                            :
        Float;
      x_angular_acceleration, y_angular_acceleration, z_angular_acceleration :
        Float;

   begin

      mpuReadfromReg (16#3B#, read_buffer, 14);
      ada_esp_log (105);

      raw_x_acceleration := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 1, MSB_in => 2);
      raw_y_acceleration := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 3, MSB_in => 4);
      raw_z_acceleration := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 5, MSB_in => 6);
      raw_temperature := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 7, MSB_in => 8);
      raw_x_angular_acceleration := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 9, MSB_in => 10);
      raw_y_angular_acceleration := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 11, MSB_in => 12);
      raw_z_angular_acceleration := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 13, MSB_in => 14);
      ada_esp_log (106);

      x_acceleration := Float (raw_x_acceleration) / 16384.0;
      y_acceleration := Float (raw_y_acceleration) / 16384.0;
      z_acceleration := Float (raw_z_acceleration) / 16384.0;
      temperature := Float (raw_temperature) / 340.0 + 36.53;
      x_angular_acceleration := Float (raw_x_angular_acceleration) / 131.0;
      y_angular_acceleration := Float (raw_y_angular_acceleration) / 131.0;
      z_angular_acceleration := Float (raw_z_angular_acceleration) / 131.0;

      ada_esp_log_gyro
        (x  => x_acceleration,
         y  => y_acceleration,
         z  => z_acceleration,
         t  => temperature,
         gx => x_angular_acceleration,
         gy => y_angular_acceleration,
         gz => z_angular_acceleration);

   end operate_mpu;

   --procedure operate_mpu;

   --procedure mpuReadfromReg (register : Integer; read_buffer : UByte_buffer14_t; length : Integer)
   --   with Import, Convention => C;

   --procedure mpuWriteReg (register : Interfaces.Unsigned_8 ; data: Interfaces.Unsigned_8)
   --   with Import, Convention => C;

   -- FUNCIONES DE INA

   procedure inaReadfromReg (ina_register : UByte_t; read_data : in out UByte_buffer_t; read_data_length : UByte_t) is
   
      register_array : constant UByte_buffer_t := (1 => ina_register);

   begin

      i2c_master_write_read_device (i2c_num => I2C_NUM, 
         slave_addr => INA_ADDR, 
         write_array => register_array, 
         write_length => 1, 
         read_array => read_data, 
         read_length => read_data_length, 
         ticks_to_wait => 2000);

   end inaReadfromReg;

   procedure inaWriteReg (ina_register : UByte_t; write_data : in UByte_buffer_t) is
   
      write_buffer : UByte_buffer_t (0 .. write_data'Length);  -- writeBuf[len+1];

   begin
      
      write_buffer(0) := ina_register;
      write_buffer(1 .. write_data'Length) := write_data;
      i2c_master_write_to_device (i2c_num => I2C_NUM, 
         slave_addr => INA_ADDR, 
         write_array => write_buffer, 
         write_length => write_data'Length, 
         ticks_to_wait => 1000);

   end inaWriteReg;

   procedure operate_ina is

   read_buffer : UByte_buffer_t (1 .. 4);

   raw_c3_shunt_voltage : Word_t;
   raw_c3_bus_voltage : Word_t;

   trimmed_c3_shunt_voltage : UWord_t;
   trimmed_c3_bus_voltage : UWord_t;

   c3_shunt_voltage : Float;
   c3_current : Float;
   c3_bus_voltage : Float;

   begin

   inaReadfromReg (ina_register => 16#05#, read_data => read_buffer, read_data_length => 2);
   
   raw_c3_shunt_voltage := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 1, MSB_in => 2);
   trimmed_c3_shunt_voltage := Shift_Right_Arithmetic(To_UWord(raw_c3_shunt_voltage), 3);
   c3_shunt_voltage := Float(UWord_to_Word(trimmed_c3_shunt_voltage)) * 0.04; -- en mV
   c3_current := c3_shunt_voltage * 10.0;

   inaReadfromReg (ina_register => 16#06#, read_data => read_buffer, read_data_length => 2);
   
   raw_c3_bus_voltage := process_mpu_Word
          (input_buffer => read_buffer, LSB_in => 1, MSB_in => 2);
   trimmed_c3_bus_voltage := Shift_Right_Arithmetic(To_UWord(raw_c3_bus_voltage), 3);
   c3_bus_voltage := Float(UWord_to_Word(trimmed_c3_bus_voltage)) * 0.008; -- en V

   ada_esp_log_ina (c3_shunt_voltage => c3_shunt_voltage, c3_current => c3_current, c3_bus_voltage => c3_bus_voltage);

   end operate_ina;

   -- FUNCIONES DE ESTADO

   procedure process_Standby_state is
   begin

      -- Inicializar estado nuevo
      if prior_state /= current_state then
         prior_state := current_state;
         ada_esp_log (101);
         gpio_set_level (PIN_LED_AMARILLO, 1);
      end if;

      -- Proceso interno del estado
      vTaskDelay (1);

      -- Revisar condiciones de transición
      if state_change and button1_pressed then
         current_state := MANUAL;
         state_change := false;
         button1_pressed := false;
      end if;

      -- Resetear estado viejo
      if prior_state /= current_state then
         gpio_set_level (PIN_LED_AMARILLO, 0);
      end if;

   end process_Standby_state;

   procedure process_Manual_state is
   begin

      -- Inicializar estado nuevo

      if prior_state /= current_state then
         prior_state := current_state;
         ada_esp_log (101);
         gpio_set_level (PIN_LED_VERDE, 1);
      end if;

      -- Proceso interno del interno

      if esp_timer_get_time >= t_1 + t_1_interval then

         t_1 := esp_timer_get_time;
         case servo_state is
            when SERVO_FULL =>
               operate_servo (SERVO_FULL);
               operate_mpu;
               operate_ina;
               --gpio_set_level(PIN_LED_ROJO, False);

            when SERVO_RESTRICTED =>
               operate_servo (SERVO_RESTRICTED);
               operate_mpu;
               operate_ina;
               --gpio_set_level(PIN_LED_ROJO, True);

            when SERVO_REDUNDANT =>
               null;
         end case;
         vTaskDelay (1);

      end if;

      -- Revisar condiciones de transición

      if state_change and button1_pressed then
         current_state := STANDBY;
         state_change := false;
         button1_pressed := false;

      elsif button2_pressed then
         button2_pressed := False;
         case servo_state is
            when SERVO_FULL =>
               servo_state := SERVO_RESTRICTED;
               gpio_set_level (PIN_LED_ROJO, 1);

            when SERVO_RESTRICTED =>
               servo_state := SERVO_FULL;
               gpio_set_level (PIN_LED_ROJO, 0);

            when SERVO_REDUNDANT =>
               null;
         end case;
         ada_esp_log (104);
      end if;

      if prior_state /= current_state then
         servo_state := SERVO_FULL;
         ada_esp_log (102);
         gpio_set_level (PIN_LED_VERDE, 0);
         gpio_set_level (PIN_LED_ROJO, 0);
         set_pwm_duty (0);
      end if;

   end process_Manual_state;

   -- FUNCIONES AUXILIARES DE INICIALIZACIÓN

   procedure ada_auxiliary_init is

   begin
      null;
   --for I in buffer_mobile_mean'Range loop
   --   buffer_mobile_mean (I) := Ada_Code.mobile_mean;
   --end loop;

   end ada_auxiliary_init;

   procedure ada_init_mpu is
   begin

      mpuWriteReg(16#6B#, 0);  -- MPU configuration
      mpuWriteReg(16#19#, 7);  -- sample rate 1KHz
      mpuWriteReg(16#1C#, 0);  -- ACC FS Range ±2g
      mpuWriteReg(16#1B#, 0);  -- GYR FS Range ±250º/s
      ada_esp_log (108);

   end ada_init_mpu;

   procedure ada_init_ina is

      data : constant UByte_buffer_t := (1 => 21, 2 => 111);

   begin

                      -- 0 001 010 1 = 21 : Canal3, 16 muestras, 2ms para bus
                      -- 01 101 111 = 111 : 2ms para shunt, modo continua shunt y bus
      inaWriteReg(16#00#, data);
      ada_esp_log (109);

   end ada_init_ina;

   -- FUNCIÓN PRINCIPAL DEL LOOP

   procedure ada_code_exec is

   begin

      case current_state is
         when STANDBY =>
            process_Standby_state;

         when MANUAL =>
            process_Manual_state;
            
         --when AUTOMATIC =>
            
            --process_Automatic_state;

         when others =>
            ada_esp_log (100); -- error code for unknown state
      end case;
   end ada_code_exec;

begin

   -- INICIALIZACIÓN DE VARIABLES

   --null;

   t_1 := 0;
   t_1_interval := 400000;

   mobile_mean := 1690;
   buffer_mobile_mean := (others => mobile_mean);

end Ada_Code;
