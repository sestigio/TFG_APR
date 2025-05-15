with Interfaces;
with System;
with Interfaces.C; use Interfaces.C;

package Ada_Code is

-- Auxiliary functions in C to be called in Ada
function esp_timer_get_time return Interfaces.Integer_64
   with Import, Convention => C;

procedure gpio_set_level (gpio_num : Integer; level : Boolean)
   with Import, Convention => C;

-- Main Ada function to be called from C
procedure ada_code_exec
   with Export, Convention => C, External_Name => "ada_code_exec";

end Ada_Code;
