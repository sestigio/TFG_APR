package body Ada_code is

use type Interfaces.Integer_64;
t_1 : Interfaces.Integer_64 := 0;
t_1_interval : Interfaces.Integer_64 := 500000;
state : Boolean := False;
used_pin : Integer := 1;
   procedure ada_code_exec is
      begin

      if esp_timer_get_time >= t_1 + t_1_interval then
         t_1 := esp_timer_get_time;
         state := not state;
      end if;

      gpio_set_level (used_pin, state);

end ada_code_exec;

end Ada_code;