##
## Auto Generated makefile by CDK
## Do not modify this file, and any manual changes will be erased!!!   
##
## BuildSet
ProjectName            :=Desktop_pet
ConfigurationName      :=BuildSet
WorkspacePath          :=./
ProjectPath            :=./
IntermediateDirectory  :=Obj
OutDir                 :=$(IntermediateDirectory)
User                   :=17297
Date                   :=19/08/2026
CDKPath                :=../../../../../AppData/Roaming/C-Sky/CDK
ToolchainPath          :=C:/Users/17297/AppData/Roaming/C-Sky/CDKRepo/Toolchain/XTGccElfNewlib/V3.4.0/R/
LinkerName             :=riscv64-unknown-elf-gcc
LinkerNameoption       :=
SIZE                   :=riscv64-unknown-elf-size
READELF                :=riscv64-unknown-elf-readelf
CHECKSUM               :=crc32
SharedObjectLinkerName :=
ObjectSuffix           :=.o
DependSuffix           :=.d
PreprocessSuffix       :=.i
DisassemSuffix         :=.asm
IHexSuffix             :=.ihex
BinSuffix              :=.bin
ExeSuffix              :=.elf
LibSuffix              :=.a
DebugSwitch            :=-g 
IncludeSwitch          :=-I
LibrarySwitch          :=-l
OutputSwitch           :=-o 
ElfInfoSwitch          :=-hlS
LibraryPathSwitch      :=-L
PreprocessorSwitch     :=-D
UnPreprocessorSwitch   :=-U
SourceSwitch           :=-c 
ObjdumpSwitch          :=-S
ObjcopySwitch          :=-O ihex
ObjcopyBinSwitch       :=-O binary
OutputFile             :=$(ProjectName)
ObjectSwitch           :=-o 
ArchiveOutputSwitch    := 
PreprocessOnlySwitch   :=-E
PreprocessOnlyDisableLineSwitch   :=-P
ObjectsFileList        :=$(IntermediateDirectory)/Desktop_pet.txt
MakeDirCommand         :=mkdir
LinkOptions            :=   -nostartfiles  -Wl,--gc-sections  -T../../boards/td1601_evb/v1.0/gcc_flash.ld  -mcpu=e906fd  -pipe 
LinkOtherFlagsOption   :=  -nostartfiles -Wl,--gc-sections -lm  -Wl,-zmax-page-size=1024 -Wl,-Map=$(ProjectPath)/Lst/$(OutputFile).map 
IncludePackagePath     :=
IncludeCPath           :=$(IncludeSwitch)../../components/chips/chip_td1601/v1.0/include $(IncludeSwitch)../../components/chips/chip_td1601/v1.0/sys $(IncludeSwitch)../../components/console/v1.0/ $(IncludeSwitch)../../components/csi/v1.0/include $(IncludeSwitch)../../components/csi/v1.0/include/core $(IncludeSwitch)../../components/freertos/v1.0/ $(IncludeSwitch)../../components/freertos/v1.0/include $(IncludeSwitch)../../components/freertos/v1.0/FreeRTOS/Source/include $(IncludeSwitch)../../components/freertos/v1.0/FreeRTOS/Source/portable/GCC/riscv/rv32fd_32gpr/tspend/ $(IncludeSwitch)../../components/minilibc/v1.0/include $(IncludeSwitch)../../components/mm/v1.0/include $(IncludeSwitch)../../boards/td1601_evb/v1.0/include  $(IncludeSwitch)include $(IncludeSwitch)include/sys $(IncludeSwitch)User_Driver/Device/ $(IncludeSwitch)User_Driver/HAL/ $(IncludeSwitch)Thread/ $(IncludeSwitch)src/user/ $(IncludeSwitch)src/flyport/ $(IncludeSwitch)src/flyport/graphics/ $(IncludeSwitch)src/include/ $(IncludeSwitch)src/uifun/  
IncludeAPath           :=$(IncludeSwitch)../../components/chips/chip_td1601/v1.0/include $(IncludeSwitch)../../components/chips/chip_td1601/v1.0/sys $(IncludeSwitch)../../components/console/v1.0/ $(IncludeSwitch)../../components/csi/v1.0/include $(IncludeSwitch)../../components/csi/v1.0/include/core $(IncludeSwitch)../../components/freertos/v1.0/ $(IncludeSwitch)../../components/freertos/v1.0/include $(IncludeSwitch)../../components/freertos/v1.0/FreeRTOS/Source/include $(IncludeSwitch)../../components/freertos/v1.0/FreeRTOS/Source/portable/GCC/riscv/rv32fd_32gpr/tspend/ $(IncludeSwitch)../../components/minilibc/v1.0/include $(IncludeSwitch)../../components/mm/v1.0/include $(IncludeSwitch)../../boards/td1601_evb/v1.0/include  $(IncludeSwitch)include $(IncludeSwitch)include/sys $(IncludeSwitch)User_Driver/Device/ $(IncludeSwitch)User_Driver/HAL/ $(IncludeSwitch)Thread/ $(IncludeSwitch)src/user/ $(IncludeSwitch)src/flyport/ $(IncludeSwitch)src/flyport/graphics/ $(IncludeSwitch)src/include/ $(IncludeSwitch)src/uifun/  
Libs                   := -Wl,--whole-archive $(LibrarySwitch)chip_td1601 $(LibrarySwitch)console $(LibrarySwitch)csi $(LibrarySwitch)freertos $(LibrarySwitch)minilibc $(LibrarySwitch)mm $(LibrarySwitch)td1601_evb  -Wl,--no-whole-archive $(LibrarySwitch)CDK_FlythingsLib  
ArLibs                 := 
PackagesLibPath        :=
LibPath                :=$(LibraryPathSwitch)Obj $(LibraryPathSwitch)src/flyport  $(PackagesLibPath) 

##
## Common variables
## AR, CXX, CC, AS, CXXFLAGS and CFLAGS can be overriden using an environment variables
##
AR       :=riscv64-unknown-elf-ar rcu
CXX      :=riscv64-unknown-elf-g++
CC       :=riscv64-unknown-elf-gcc
AS       :=riscv64-unknown-elf-gcc
OBJDUMP  :=riscv64-unknown-elf-objdump
OBJCOPY  :=riscv64-unknown-elf-objcopy
CXXFLAGS :=$(PreprocessorSwitch)USE_CHIP_TD1601 $(PreprocessorSwitch)USE_CONSOLE $(PreprocessorSwitch)USE_CSI $(PreprocessorSwitch)USE_FREERTOS $(PreprocessorSwitch)USE_MINILIBC $(PreprocessorSwitch)USE_MM $(PreprocessorSwitch)USE_TD1601_EVB   -Os -g  -Os -g $(PreprocessorSwitch)CONFIG_ARCH_INTERRUPTSTACK=4096 $(PreprocessorSwitch)CONFIG_BENCHMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_COREMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_DHRY=1 $(PreprocessorSwitch)CONFIG_CHIP_TD1601=1 $(PreprocessorSwitch)CONFIG_CPU_E906FD=1 $(PreprocessorSwitch)CONFIG_DEBUG_MODE=1 $(PreprocessorSwitch)CONFIG_KERNEL_FREERTOS=1 $(PreprocessorSwitch)CONFIG_KERNEL_WORKQUEUE=1 $(PreprocessorSwitch)CONFIG_SUPPORT_TSPEND=1 $(PreprocessorSwitch)CONFIG_SYSTICK_HZ=1000 $(PreprocessorSwitch)CONFIG_XIP=1   -mcpu=e906fd   -Os  -g -Wno-implicit-function-declaration -pipe 
CFLAGS   :=$(PreprocessorSwitch)USE_CHIP_TD1601 $(PreprocessorSwitch)USE_CONSOLE $(PreprocessorSwitch)USE_CSI $(PreprocessorSwitch)USE_FREERTOS $(PreprocessorSwitch)USE_MINILIBC $(PreprocessorSwitch)USE_MM $(PreprocessorSwitch)USE_TD1601_EVB   -Wno-unused-function -O2 -g -nostdlib -Wpointer-arith -Wall -Wl,-EL -ffunction-sections -fdata-sections -fdata-sections -Os -g  $(PreprocessorSwitch)CONFIG_ARCH_INTERRUPTSTACK=4096 $(PreprocessorSwitch)CONFIG_BENCHMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_COREMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_DHRY=1 $(PreprocessorSwitch)CONFIG_CHIP_TD1601=1 $(PreprocessorSwitch)CONFIG_CPU_E906FD=1 $(PreprocessorSwitch)CONFIG_DEBUG_MODE=1 $(PreprocessorSwitch)CONFIG_KERNEL_FREERTOS=1 $(PreprocessorSwitch)CONFIG_KERNEL_WORKQUEUE=1 $(PreprocessorSwitch)CONFIG_SUPPORT_TSPEND=1 $(PreprocessorSwitch)CONFIG_SYSTICK_HZ=1000 $(PreprocessorSwitch)CONFIG_XIP=1   -mcpu=e906fd   -Os  -g -Wno-implicit-function-declaration -pipe 
ASFLAGS  :=$(PreprocessorSwitch)USE_CHIP_TD1601 $(PreprocessorSwitch)USE_CONSOLE $(PreprocessorSwitch)USE_CSI $(PreprocessorSwitch)USE_FREERTOS $(PreprocessorSwitch)USE_MINILIBC $(PreprocessorSwitch)USE_MM $(PreprocessorSwitch)USE_TD1601_EVB    $(PreprocessorSwitch)CONFIG_ARCH_INTERRUPTSTACK=4096 $(PreprocessorSwitch)CONFIG_BENCHMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_COREMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_DHRY=1 $(PreprocessorSwitch)CONFIG_CHIP_TD1601=1 $(PreprocessorSwitch)CONFIG_CPU_E906FD=1 $(PreprocessorSwitch)CONFIG_DEBUG_MODE=1 $(PreprocessorSwitch)CONFIG_KERNEL_FREERTOS=1 $(PreprocessorSwitch)CONFIG_KERNEL_WORKQUEUE=1 $(PreprocessorSwitch)CONFIG_SUPPORT_TSPEND=1 $(PreprocessorSwitch)CONFIG_SYSTICK_HZ=1000 $(PreprocessorSwitch)CONFIG_XIP=1   -mcpu=e906fd -pipe 
PreprocessFlags  :=$(PreprocessorSwitch)USE_CHIP_TD1601 $(PreprocessorSwitch)USE_CONSOLE $(PreprocessorSwitch)USE_CSI $(PreprocessorSwitch)USE_FREERTOS $(PreprocessorSwitch)USE_MINILIBC $(PreprocessorSwitch)USE_MM $(PreprocessorSwitch)USE_TD1601_EVB   -Wno-unused-function -O2 -g -nostdlib -Wpointer-arith -Wall -Wl,-EL -ffunction-sections -fdata-sections -fdata-sections -Os -g  $(PreprocessorSwitch)CONFIG_ARCH_INTERRUPTSTACK=4096 $(PreprocessorSwitch)CONFIG_BENCHMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_COREMARK=1 $(PreprocessorSwitch)CONFIG_BENCHMARK_DHRY=1 $(PreprocessorSwitch)CONFIG_CHIP_TD1601=1 $(PreprocessorSwitch)CONFIG_CPU_E906FD=1 $(PreprocessorSwitch)CONFIG_DEBUG_MODE=1 $(PreprocessorSwitch)CONFIG_KERNEL_FREERTOS=1 $(PreprocessorSwitch)CONFIG_KERNEL_WORKQUEUE=1 $(PreprocessorSwitch)CONFIG_SUPPORT_TSPEND=1 $(PreprocessorSwitch)CONFIG_SYSTICK_HZ=1000 $(PreprocessorSwitch)CONFIG_XIP=1   -mcpu=e906fd   -Os  -g -Wno-implicit-function-declaration -pipe 


Objects0=$(IntermediateDirectory)/Thread_AI_Task$(ObjectSuffix) $(IntermediateDirectory)/Thread_Gimbal_Task$(ObjectSuffix) $(IntermediateDirectory)/Thread_Motor_Task$(ObjectSuffix) $(IntermediateDirectory)/Thread_UI_Task$(ObjectSuffix) $(IntermediateDirectory)/Thread_app_msg$(ObjectSuffix) $(IntermediateDirectory)/Thread_infrared_task$(ObjectSuffix) $(IntermediateDirectory)/Thread_weak_up_task$(ObjectSuffix) $(IntermediateDirectory)/Device_AI_module$(ObjectSuffix) $(IntermediateDirectory)/Device_Gimbal$(ObjectSuffix) $(IntermediateDirectory)/Device_IMU$(ObjectSuffix) \
	$(IntermediateDirectory)/Device_Motor_Control$(ObjectSuffix) $(IntermediateDirectory)/Device_attitude$(ObjectSuffix) $(IntermediateDirectory)/Device_infrared$(ObjectSuffix) $(IntermediateDirectory)/Device_lsm6dso16is_reg$(ObjectSuffix) $(IntermediateDirectory)/HAL_u_i2c$(ObjectSuffix) $(IntermediateDirectory)/HAL_u_motor$(ObjectSuffix) $(IntermediateDirectory)/HAL_u_pwm$(ObjectSuffix) $(IntermediateDirectory)/HAL_u_spi$(ObjectSuffix) $(IntermediateDirectory)/HAL_u_uart$(ObjectSuffix) $(IntermediateDirectory)/chip_config$(ObjectSuffix) \
	$(IntermediateDirectory)/src_board_init$(ObjectSuffix) $(IntermediateDirectory)/flyport_ICNT8952BN$(ObjectSuffix) $(IntermediateDirectory)/flyport_SDL_event$(ObjectSuffix) $(IntermediateDirectory)/flyport_SDL_timer$(ObjectSuffix) $(IntermediateDirectory)/flyport_SerialFlash$(ObjectSuffix) $(IntermediateDirectory)/graphics_video$(ObjectSuffix) $(IntermediateDirectory)/flyport_qspiflash$(ObjectSuffix) $(IntermediateDirectory)/src_main$(ObjectSuffix) $(IntermediateDirectory)/logic_main$(ObjectSuffix) $(IntermediateDirectory)/logic_page1$(ObjectSuffix) \
	$(IntermediateDirectory)/logic_page2$(ObjectSuffix) $(IntermediateDirectory)/logic_page3$(ObjectSuffix) $(IntermediateDirectory)/logic_page4$(ObjectSuffix) $(IntermediateDirectory)/logic_page5$(ObjectSuffix) $(IntermediateDirectory)/logic_page6$(ObjectSuffix) $(IntermediateDirectory)/uifun_ui_context$(ObjectSuffix) $(IntermediateDirectory)/user_devmodule$(ObjectSuffix) $(IntermediateDirectory)/user_dgus_cmd$(ObjectSuffix) $(IntermediateDirectory)/user_other_app$(ObjectSuffix) $(IntermediateDirectory)/user_other_func$(ObjectSuffix) \
	$(IntermediateDirectory)/user_ring$(ObjectSuffix) $(IntermediateDirectory)/user_uartupgradedev$(ObjectSuffix) $(IntermediateDirectory)/user_usermain$(ObjectSuffix) 



Objects=$(Objects0) 

##
## Main Build Targets 
##
.PHONY: all
all: $(IntermediateDirectory)/$(OutputFile)

$(IntermediateDirectory)/$(OutputFile):  $(Objects) Always_Link 
	$(LinkerName) $(OutputSwitch) $(IntermediateDirectory)/$(OutputFile)$(ExeSuffix) $(LinkerNameoption) -Wl,-Map=$(ProjectPath)/Lst/$(OutputFile).map  @$(ObjectsFileList)  $(LinkOptions) $(LibPath) $(Libs) $(LinkOtherFlagsOption)
	-@mv $(ProjectPath)/Lst/$(OutputFile).map $(ProjectPath)/Lst/$(OutputFile).temp && $(READELF) $(ElfInfoSwitch) $(ProjectPath)/Obj/$(OutputFile)$(ExeSuffix) > $(ProjectPath)/Lst/$(OutputFile).map && echo ====================================================================== >> $(ProjectPath)/Lst/$(OutputFile).map && cat $(ProjectPath)/Lst/$(OutputFile).temp >> $(ProjectPath)/Lst/$(OutputFile).map && rm -rf $(ProjectPath)/Lst/$(OutputFile).temp
	$(OBJCOPY) $(ObjcopySwitch) $(ProjectPath)/$(IntermediateDirectory)/$(OutputFile)$(ExeSuffix)  $(ProjectPath)/Obj/$(OutputFile)$(IHexSuffix) 
	$(OBJDUMP) $(ObjdumpSwitch) $(ProjectPath)/$(IntermediateDirectory)/$(OutputFile)$(ExeSuffix)  > $(ProjectPath)/Lst/$(OutputFile)$(DisassemSuffix) 
	@echo size of target:
	@$(SIZE) $(ProjectPath)$(IntermediateDirectory)/$(OutputFile)$(ExeSuffix) 
	@echo -n checksum value of target:  
	@$(CHECKSUM) $(ProjectPath)/$(IntermediateDirectory)/$(OutputFile)$(ExeSuffix) 
	@Desktop_pet.modify.bat $(IntermediateDirectory) $(OutputFile)$(ExeSuffix) 

Always_Link:


##
## Objects
##
$(IntermediateDirectory)/Thread_AI_Task$(ObjectSuffix): Thread/AI_Task.c  
	$(CC) $(SourceSwitch) Thread/AI_Task.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Thread_AI_Task$(ObjectSuffix) -MF$(IntermediateDirectory)/Thread_AI_Task$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Thread_AI_Task$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Thread_AI_Task$(PreprocessSuffix): Thread/AI_Task.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Thread_AI_Task$(PreprocessSuffix) Thread/AI_Task.c

$(IntermediateDirectory)/Thread_Gimbal_Task$(ObjectSuffix): Thread/Gimbal_Task.c  
	$(CC) $(SourceSwitch) Thread/Gimbal_Task.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Thread_Gimbal_Task$(ObjectSuffix) -MF$(IntermediateDirectory)/Thread_Gimbal_Task$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Thread_Gimbal_Task$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Thread_Gimbal_Task$(PreprocessSuffix): Thread/Gimbal_Task.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Thread_Gimbal_Task$(PreprocessSuffix) Thread/Gimbal_Task.c

$(IntermediateDirectory)/Thread_Motor_Task$(ObjectSuffix): Thread/Motor_Task.c  
	$(CC) $(SourceSwitch) Thread/Motor_Task.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Thread_Motor_Task$(ObjectSuffix) -MF$(IntermediateDirectory)/Thread_Motor_Task$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Thread_Motor_Task$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Thread_Motor_Task$(PreprocessSuffix): Thread/Motor_Task.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Thread_Motor_Task$(PreprocessSuffix) Thread/Motor_Task.c

$(IntermediateDirectory)/Thread_UI_Task$(ObjectSuffix): Thread/UI_Task.c  
	$(CC) $(SourceSwitch) Thread/UI_Task.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Thread_UI_Task$(ObjectSuffix) -MF$(IntermediateDirectory)/Thread_UI_Task$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Thread_UI_Task$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Thread_UI_Task$(PreprocessSuffix): Thread/UI_Task.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Thread_UI_Task$(PreprocessSuffix) Thread/UI_Task.c

$(IntermediateDirectory)/Thread_app_msg$(ObjectSuffix): Thread/app_msg.c  
	$(CC) $(SourceSwitch) Thread/app_msg.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Thread_app_msg$(ObjectSuffix) -MF$(IntermediateDirectory)/Thread_app_msg$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Thread_app_msg$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Thread_app_msg$(PreprocessSuffix): Thread/app_msg.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Thread_app_msg$(PreprocessSuffix) Thread/app_msg.c

$(IntermediateDirectory)/Thread_infrared_task$(ObjectSuffix): Thread/infrared_task.c  
	$(CC) $(SourceSwitch) Thread/infrared_task.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Thread_infrared_task$(ObjectSuffix) -MF$(IntermediateDirectory)/Thread_infrared_task$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Thread_infrared_task$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Thread_infrared_task$(PreprocessSuffix): Thread/infrared_task.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Thread_infrared_task$(PreprocessSuffix) Thread/infrared_task.c

$(IntermediateDirectory)/Thread_weak_up_task$(ObjectSuffix): Thread/weak_up_task.c  
	$(CC) $(SourceSwitch) Thread/weak_up_task.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Thread_weak_up_task$(ObjectSuffix) -MF$(IntermediateDirectory)/Thread_weak_up_task$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Thread_weak_up_task$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Thread_weak_up_task$(PreprocessSuffix): Thread/weak_up_task.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Thread_weak_up_task$(PreprocessSuffix) Thread/weak_up_task.c

$(IntermediateDirectory)/Device_AI_module$(ObjectSuffix): User_Driver/Device/AI_module.c  
	$(CC) $(SourceSwitch) User_Driver/Device/AI_module.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Device_AI_module$(ObjectSuffix) -MF$(IntermediateDirectory)/Device_AI_module$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Device_AI_module$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Device_AI_module$(PreprocessSuffix): User_Driver/Device/AI_module.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Device_AI_module$(PreprocessSuffix) User_Driver/Device/AI_module.c

$(IntermediateDirectory)/Device_Gimbal$(ObjectSuffix): User_Driver/Device/Gimbal.c  
	$(CC) $(SourceSwitch) User_Driver/Device/Gimbal.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Device_Gimbal$(ObjectSuffix) -MF$(IntermediateDirectory)/Device_Gimbal$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Device_Gimbal$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Device_Gimbal$(PreprocessSuffix): User_Driver/Device/Gimbal.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Device_Gimbal$(PreprocessSuffix) User_Driver/Device/Gimbal.c

$(IntermediateDirectory)/Device_IMU$(ObjectSuffix): User_Driver/Device/IMU.c  
	$(CC) $(SourceSwitch) User_Driver/Device/IMU.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Device_IMU$(ObjectSuffix) -MF$(IntermediateDirectory)/Device_IMU$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Device_IMU$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Device_IMU$(PreprocessSuffix): User_Driver/Device/IMU.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Device_IMU$(PreprocessSuffix) User_Driver/Device/IMU.c

$(IntermediateDirectory)/Device_Motor_Control$(ObjectSuffix): User_Driver/Device/Motor_Control.c  
	$(CC) $(SourceSwitch) User_Driver/Device/Motor_Control.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Device_Motor_Control$(ObjectSuffix) -MF$(IntermediateDirectory)/Device_Motor_Control$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Device_Motor_Control$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Device_Motor_Control$(PreprocessSuffix): User_Driver/Device/Motor_Control.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Device_Motor_Control$(PreprocessSuffix) User_Driver/Device/Motor_Control.c

$(IntermediateDirectory)/Device_attitude$(ObjectSuffix): User_Driver/Device/attitude.c  
	$(CC) $(SourceSwitch) User_Driver/Device/attitude.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Device_attitude$(ObjectSuffix) -MF$(IntermediateDirectory)/Device_attitude$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Device_attitude$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Device_attitude$(PreprocessSuffix): User_Driver/Device/attitude.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Device_attitude$(PreprocessSuffix) User_Driver/Device/attitude.c

$(IntermediateDirectory)/Device_infrared$(ObjectSuffix): User_Driver/Device/infrared.c  
	$(CC) $(SourceSwitch) User_Driver/Device/infrared.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Device_infrared$(ObjectSuffix) -MF$(IntermediateDirectory)/Device_infrared$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Device_infrared$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Device_infrared$(PreprocessSuffix): User_Driver/Device/infrared.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Device_infrared$(PreprocessSuffix) User_Driver/Device/infrared.c

$(IntermediateDirectory)/Device_lsm6dso16is_reg$(ObjectSuffix): User_Driver/Device/lsm6dso16is_reg.c  
	$(CC) $(SourceSwitch) User_Driver/Device/lsm6dso16is_reg.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/Device_lsm6dso16is_reg$(ObjectSuffix) -MF$(IntermediateDirectory)/Device_lsm6dso16is_reg$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/Device_lsm6dso16is_reg$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/Device_lsm6dso16is_reg$(PreprocessSuffix): User_Driver/Device/lsm6dso16is_reg.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/Device_lsm6dso16is_reg$(PreprocessSuffix) User_Driver/Device/lsm6dso16is_reg.c

$(IntermediateDirectory)/HAL_u_i2c$(ObjectSuffix): User_Driver/HAL/u_i2c.c  
	$(CC) $(SourceSwitch) User_Driver/HAL/u_i2c.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/HAL_u_i2c$(ObjectSuffix) -MF$(IntermediateDirectory)/HAL_u_i2c$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/HAL_u_i2c$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/HAL_u_i2c$(PreprocessSuffix): User_Driver/HAL/u_i2c.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/HAL_u_i2c$(PreprocessSuffix) User_Driver/HAL/u_i2c.c

$(IntermediateDirectory)/HAL_u_motor$(ObjectSuffix): User_Driver/HAL/u_motor.c  
	$(CC) $(SourceSwitch) User_Driver/HAL/u_motor.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/HAL_u_motor$(ObjectSuffix) -MF$(IntermediateDirectory)/HAL_u_motor$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/HAL_u_motor$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/HAL_u_motor$(PreprocessSuffix): User_Driver/HAL/u_motor.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/HAL_u_motor$(PreprocessSuffix) User_Driver/HAL/u_motor.c

$(IntermediateDirectory)/HAL_u_pwm$(ObjectSuffix): User_Driver/HAL/u_pwm.c  
	$(CC) $(SourceSwitch) User_Driver/HAL/u_pwm.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/HAL_u_pwm$(ObjectSuffix) -MF$(IntermediateDirectory)/HAL_u_pwm$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/HAL_u_pwm$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/HAL_u_pwm$(PreprocessSuffix): User_Driver/HAL/u_pwm.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/HAL_u_pwm$(PreprocessSuffix) User_Driver/HAL/u_pwm.c

$(IntermediateDirectory)/HAL_u_spi$(ObjectSuffix): User_Driver/HAL/u_spi.c  
	$(CC) $(SourceSwitch) User_Driver/HAL/u_spi.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/HAL_u_spi$(ObjectSuffix) -MF$(IntermediateDirectory)/HAL_u_spi$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/HAL_u_spi$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/HAL_u_spi$(PreprocessSuffix): User_Driver/HAL/u_spi.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/HAL_u_spi$(PreprocessSuffix) User_Driver/HAL/u_spi.c

$(IntermediateDirectory)/HAL_u_uart$(ObjectSuffix): User_Driver/HAL/u_uart.c  
	$(CC) $(SourceSwitch) User_Driver/HAL/u_uart.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/HAL_u_uart$(ObjectSuffix) -MF$(IntermediateDirectory)/HAL_u_uart$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/HAL_u_uart$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/HAL_u_uart$(PreprocessSuffix): User_Driver/HAL/u_uart.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/HAL_u_uart$(PreprocessSuffix) User_Driver/HAL/u_uart.c

$(IntermediateDirectory)/chip_config$(ObjectSuffix): chip_config.c  
	$(CC) $(SourceSwitch) chip_config.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/chip_config$(ObjectSuffix) -MF$(IntermediateDirectory)/chip_config$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/chip_config$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/chip_config$(PreprocessSuffix): chip_config.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/chip_config$(PreprocessSuffix) chip_config.c

$(IntermediateDirectory)/src_board_init$(ObjectSuffix): src/board_init.c  
	$(CC) $(SourceSwitch) src/board_init.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/src_board_init$(ObjectSuffix) -MF$(IntermediateDirectory)/src_board_init$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/src_board_init$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/src_board_init$(PreprocessSuffix): src/board_init.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/src_board_init$(PreprocessSuffix) src/board_init.c

$(IntermediateDirectory)/flyport_ICNT8952BN$(ObjectSuffix): src/flyport/ICNT8952BN.c  
	$(CC) $(SourceSwitch) src/flyport/ICNT8952BN.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/flyport_ICNT8952BN$(ObjectSuffix) -MF$(IntermediateDirectory)/flyport_ICNT8952BN$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/flyport_ICNT8952BN$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/flyport_ICNT8952BN$(PreprocessSuffix): src/flyport/ICNT8952BN.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/flyport_ICNT8952BN$(PreprocessSuffix) src/flyport/ICNT8952BN.c

$(IntermediateDirectory)/flyport_SDL_event$(ObjectSuffix): src/flyport/SDL_event.c  
	$(CC) $(SourceSwitch) src/flyport/SDL_event.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/flyport_SDL_event$(ObjectSuffix) -MF$(IntermediateDirectory)/flyport_SDL_event$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/flyport_SDL_event$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/flyport_SDL_event$(PreprocessSuffix): src/flyport/SDL_event.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/flyport_SDL_event$(PreprocessSuffix) src/flyport/SDL_event.c

$(IntermediateDirectory)/flyport_SDL_timer$(ObjectSuffix): src/flyport/SDL_timer.c  
	$(CC) $(SourceSwitch) src/flyport/SDL_timer.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/flyport_SDL_timer$(ObjectSuffix) -MF$(IntermediateDirectory)/flyport_SDL_timer$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/flyport_SDL_timer$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/flyport_SDL_timer$(PreprocessSuffix): src/flyport/SDL_timer.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/flyport_SDL_timer$(PreprocessSuffix) src/flyport/SDL_timer.c

$(IntermediateDirectory)/flyport_SerialFlash$(ObjectSuffix): src/flyport/SerialFlash.c  
	$(CC) $(SourceSwitch) src/flyport/SerialFlash.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/flyport_SerialFlash$(ObjectSuffix) -MF$(IntermediateDirectory)/flyport_SerialFlash$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/flyport_SerialFlash$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/flyport_SerialFlash$(PreprocessSuffix): src/flyport/SerialFlash.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/flyport_SerialFlash$(PreprocessSuffix) src/flyport/SerialFlash.c

$(IntermediateDirectory)/graphics_video$(ObjectSuffix): src/flyport/graphics/video.c  
	$(CC) $(SourceSwitch) src/flyport/graphics/video.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/graphics_video$(ObjectSuffix) -MF$(IntermediateDirectory)/graphics_video$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/graphics_video$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/graphics_video$(PreprocessSuffix): src/flyport/graphics/video.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/graphics_video$(PreprocessSuffix) src/flyport/graphics/video.c

$(IntermediateDirectory)/flyport_qspiflash$(ObjectSuffix): src/flyport/qspiflash.c  
	$(CC) $(SourceSwitch) src/flyport/qspiflash.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/flyport_qspiflash$(ObjectSuffix) -MF$(IntermediateDirectory)/flyport_qspiflash$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/flyport_qspiflash$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/flyport_qspiflash$(PreprocessSuffix): src/flyport/qspiflash.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/flyport_qspiflash$(PreprocessSuffix) src/flyport/qspiflash.c

$(IntermediateDirectory)/src_main$(ObjectSuffix): src/main.c  
	$(CC) $(SourceSwitch) src/main.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/src_main$(ObjectSuffix) -MF$(IntermediateDirectory)/src_main$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/src_main$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/src_main$(PreprocessSuffix): src/main.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/src_main$(PreprocessSuffix) src/main.c

$(IntermediateDirectory)/logic_main$(ObjectSuffix): src/uifun/logic/main.c  
	$(CC) $(SourceSwitch) src/uifun/logic/main.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/logic_main$(ObjectSuffix) -MF$(IntermediateDirectory)/logic_main$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/logic_main$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/logic_main$(PreprocessSuffix): src/uifun/logic/main.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/logic_main$(PreprocessSuffix) src/uifun/logic/main.c

$(IntermediateDirectory)/logic_page1$(ObjectSuffix): src/uifun/logic/page1.c  
	$(CC) $(SourceSwitch) src/uifun/logic/page1.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/logic_page1$(ObjectSuffix) -MF$(IntermediateDirectory)/logic_page1$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/logic_page1$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/logic_page1$(PreprocessSuffix): src/uifun/logic/page1.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/logic_page1$(PreprocessSuffix) src/uifun/logic/page1.c

$(IntermediateDirectory)/logic_page2$(ObjectSuffix): src/uifun/logic/page2.c  
	$(CC) $(SourceSwitch) src/uifun/logic/page2.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/logic_page2$(ObjectSuffix) -MF$(IntermediateDirectory)/logic_page2$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/logic_page2$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/logic_page2$(PreprocessSuffix): src/uifun/logic/page2.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/logic_page2$(PreprocessSuffix) src/uifun/logic/page2.c

$(IntermediateDirectory)/logic_page3$(ObjectSuffix): src/uifun/logic/page3.c  
	$(CC) $(SourceSwitch) src/uifun/logic/page3.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/logic_page3$(ObjectSuffix) -MF$(IntermediateDirectory)/logic_page3$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/logic_page3$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/logic_page3$(PreprocessSuffix): src/uifun/logic/page3.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/logic_page3$(PreprocessSuffix) src/uifun/logic/page3.c

$(IntermediateDirectory)/logic_page4$(ObjectSuffix): src/uifun/logic/page4.c  
	$(CC) $(SourceSwitch) src/uifun/logic/page4.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/logic_page4$(ObjectSuffix) -MF$(IntermediateDirectory)/logic_page4$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/logic_page4$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/logic_page4$(PreprocessSuffix): src/uifun/logic/page4.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/logic_page4$(PreprocessSuffix) src/uifun/logic/page4.c

$(IntermediateDirectory)/logic_page5$(ObjectSuffix): src/uifun/logic/page5.c  
	$(CC) $(SourceSwitch) src/uifun/logic/page5.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/logic_page5$(ObjectSuffix) -MF$(IntermediateDirectory)/logic_page5$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/logic_page5$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/logic_page5$(PreprocessSuffix): src/uifun/logic/page5.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/logic_page5$(PreprocessSuffix) src/uifun/logic/page5.c

$(IntermediateDirectory)/logic_page6$(ObjectSuffix): src/uifun/logic/page6.c  
	$(CC) $(SourceSwitch) src/uifun/logic/page6.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/logic_page6$(ObjectSuffix) -MF$(IntermediateDirectory)/logic_page6$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/logic_page6$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/logic_page6$(PreprocessSuffix): src/uifun/logic/page6.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/logic_page6$(PreprocessSuffix) src/uifun/logic/page6.c

$(IntermediateDirectory)/uifun_ui_context$(ObjectSuffix): src/uifun/ui_context.c  
	$(CC) $(SourceSwitch) src/uifun/ui_context.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/uifun_ui_context$(ObjectSuffix) -MF$(IntermediateDirectory)/uifun_ui_context$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/uifun_ui_context$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/uifun_ui_context$(PreprocessSuffix): src/uifun/ui_context.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/uifun_ui_context$(PreprocessSuffix) src/uifun/ui_context.c

$(IntermediateDirectory)/user_devmodule$(ObjectSuffix): src/user/devmodule.c  
	$(CC) $(SourceSwitch) src/user/devmodule.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/user_devmodule$(ObjectSuffix) -MF$(IntermediateDirectory)/user_devmodule$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/user_devmodule$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/user_devmodule$(PreprocessSuffix): src/user/devmodule.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/user_devmodule$(PreprocessSuffix) src/user/devmodule.c

$(IntermediateDirectory)/user_dgus_cmd$(ObjectSuffix): src/user/dgus_cmd.c  
	$(CC) $(SourceSwitch) src/user/dgus_cmd.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/user_dgus_cmd$(ObjectSuffix) -MF$(IntermediateDirectory)/user_dgus_cmd$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/user_dgus_cmd$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/user_dgus_cmd$(PreprocessSuffix): src/user/dgus_cmd.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/user_dgus_cmd$(PreprocessSuffix) src/user/dgus_cmd.c

$(IntermediateDirectory)/user_other_app$(ObjectSuffix): src/user/other_app.c  
	$(CC) $(SourceSwitch) src/user/other_app.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/user_other_app$(ObjectSuffix) -MF$(IntermediateDirectory)/user_other_app$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/user_other_app$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/user_other_app$(PreprocessSuffix): src/user/other_app.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/user_other_app$(PreprocessSuffix) src/user/other_app.c

$(IntermediateDirectory)/user_other_func$(ObjectSuffix): src/user/other_func.c  
	$(CC) $(SourceSwitch) src/user/other_func.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/user_other_func$(ObjectSuffix) -MF$(IntermediateDirectory)/user_other_func$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/user_other_func$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/user_other_func$(PreprocessSuffix): src/user/other_func.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/user_other_func$(PreprocessSuffix) src/user/other_func.c

$(IntermediateDirectory)/user_ring$(ObjectSuffix): src/user/ring.c  
	$(CC) $(SourceSwitch) src/user/ring.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/user_ring$(ObjectSuffix) -MF$(IntermediateDirectory)/user_ring$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/user_ring$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/user_ring$(PreprocessSuffix): src/user/ring.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/user_ring$(PreprocessSuffix) src/user/ring.c

$(IntermediateDirectory)/user_uartupgradedev$(ObjectSuffix): src/user/uartupgradedev.c  
	$(CC) $(SourceSwitch) src/user/uartupgradedev.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/user_uartupgradedev$(ObjectSuffix) -MF$(IntermediateDirectory)/user_uartupgradedev$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/user_uartupgradedev$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/user_uartupgradedev$(PreprocessSuffix): src/user/uartupgradedev.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/user_uartupgradedev$(PreprocessSuffix) src/user/uartupgradedev.c

$(IntermediateDirectory)/user_usermain$(ObjectSuffix): src/user/usermain.c  
	$(CC) $(SourceSwitch) src/user/usermain.c $(CFLAGS) -MMD -MP -MT$(IntermediateDirectory)/user_usermain$(ObjectSuffix) -MF$(IntermediateDirectory)/user_usermain$(DependSuffix) $(ObjectSwitch)$(IntermediateDirectory)/user_usermain$(ObjectSuffix) $(IncludeCPath) $(IncludePackagePath)
Lst/user_usermain$(PreprocessSuffix): src/user/usermain.c
	$(CC) $(CFLAGS)$(IncludeCPath) $(PreprocessOnlySwitch) $(OutputSwitch) Lst/user_usermain$(PreprocessSuffix) src/user/usermain.c


-include $(IntermediateDirectory)/*$(DependSuffix)
