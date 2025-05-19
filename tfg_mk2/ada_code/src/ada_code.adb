
package body Ada_Code is




-- BOTÓN



-- JOYSTICK


function reading_mobile_mean return Integer is

   averaged_reading, new_reading, index10_write  : Integer;
   begin
      new_reading := adc1_get_raw (4);
      averaged_reading := mobile_mean + ((new_reading - buffer_mobile_mean(index10_read))/ADC_BUFFER_SIZE);

      index10_write := index10_read;
      buffer_mobile_mean(index10_write) := new_reading;
      index10_read := (index10_read + 1) mod 10;
      
   return averaged_reading;

end reading_mobile_mean;

-- SERVO

procedure operate_servo is

   --max_duty_cycle : constant := 490;
   --min_duty_cycle : constant := 110;

   max_mean_reading : constant := 4092;
   min_mean_reading : constant := 2454; -- correspondiente a 120 grados del potenciometro (2/5 del arco de 300 grados)desde el tope max

   begin

   mobile_mean := reading_mobile_mean;
   if    mobile_mean > max_mean_reading then
      mobile_mean := max_mean_reading;
   elsif mobile_mean < min_mean_reading then
      mobile_mean := min_mean_reading;
   end if;
   
   ada_esp_log (102); -- Mostrar nueva media móvil
   duty_cycle := ((mobile_mean-2455) * 380)/1637 + 110; -- 120 grados (rango de mov del palillo) es al rango total del pot lo que 1636 a 4096
                                                         -- 4092 - 1637 = 2455

   set_pwm_duty(duty_cycle);
   --servo_bearing := (mobile_mean-1636-1227) * 90 / 1227; -- 2454/2 = 1227
   servo_bearing := (duty_cycle-300) * 90 / 190;
   ada_esp_log (103); -- Mostrar ángulo del servo

end operate_servo;

-- MPU

--procedure operate_mpu;

--procedure mpuReadfromReg (register : Integer; read_buffer : general_buffer; length : Integer)
--   with Import, Convention => C;

--procedure mpuWriteReg (register : Interfaces.Unsigned_8 ; data: Interfaces.Unsigned_8)
--   with Import, Convention => C;

-- ESTADOS

procedure process_Standby_state is
   begin

   -- Inicializar estado nuevo
   if prior_state /= current_state then
      prior_state := current_state;
      ada_esp_log (101);
      gpio_set_level (PIN_LED_AMARILLO, True);
   end if;

   -- Proceso interno del interno
   vTaskDelay (1);

   -- Revisar condiciones de transición
   if state_change and button_pressed then
      current_state := MANUAL;
      state_change := false;
      button_pressed := false;
   end if;

   -- Resetear estado viejo
   if prior_state /= current_state then
      gpio_set_level (PIN_LED_AMARILLO, False);
   end if;

end process_Standby_state;

procedure process_Manual_state is
   begin

   -- Inicializar estado nuevo
    
   if prior_state /= current_state then
      prior_state := current_state;
      ada_esp_log (101);
      gpio_set_level(PIN_LED_VERDE, True);
   end if;

   -- Proceso interno del interno
   if esp_timer_get_time >= t_1 + t_1_interval then
         t_1 := esp_timer_get_time;
         operate_servo;
         vTaskDelay (1);
   end if;

   -- Revisar condiciones de transición
   if state_change and button_pressed then
      current_state := STANDBY;
      state_change := false;
      button_pressed := false;
   end if;

   if prior_state /= current_state then
      gpio_set_level (PIN_LED_VERDE, False);
      set_pwm_duty (0);
   end if;

end process_Manual_state;

-- DECLARACIÓN INICIAL

procedure ada_auxiliary_init is

   begin
   null;
   --for I in buffer_mobile_mean'Range loop
   --   buffer_mobile_mean (I) := Ada_Code.mobile_mean;
   --end loop;

end ada_auxiliary_init;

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


   mobile_mean := 2863;
   buffer_mobile_mean := (others => mobile_mean);


end Ada_Code;