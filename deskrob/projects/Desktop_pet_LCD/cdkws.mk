.PHONY: clean All Project_Title Project_PreBuild chip_td1601 console csi freertos minilibc mm td1601_evb Project_Build Project_PostBuild

All: Project_Title Project_PreBuild chip_td1601 console csi freertos minilibc mm td1601_evb Project_Build Project_PostBuild

Project_Title:
	@echo "----------Building project:[ Desktop_pet - BuildSet ]----------"

Project_PreBuild:
	@echo Executing Pre Build commands ...
	@export BOARD_PATH="C:/Users/17297/Desktop/file/deskrob/boards/td1601_evb/v1.0" CDKPath="C:/Users/17297/AppData/Roaming/C-Sky/CDK" CDK_VERSION="V2.24.19" CHIP_PATH="C:/Users/17297/Desktop/file/deskrob/components/chips/chip_td1601/v1.0" CPU="E906FD" ProjectName="Desktop_pet" ProjectPath="C:/Users/17297/Desktop/file/deskrob/projects/Desktop_pet_LCD/" SOLUTION_PATH="C:/Users/17297/Desktop/file/deskrob/projects/Desktop_pet_LCD/" chip_td1601="V1.0.0" console="V1.0.0" csi="V1.0.0" freertos="V1.0.0" minilibc="V1.0.0" mm="V1.0.0" td1601_evb="V1.0.0" && "C:/Users/17297/Desktop/file/deskrob/projects/Desktop_pet_LCD/utilities/pre_build.sh"
	@echo Done

chip_td1601:
	@make -r -f Obj/BuildSet/Packages/chip_td1601/V1.0.0/Makefile -j 12 -C  ./ 

console:
	@make -r -f Obj/BuildSet/Packages/console/V1.0.0/Makefile -j 12 -C  ./ 

csi:
	@make -r -f Obj/BuildSet/Packages/csi/V1.0.0/Makefile -j 12 -C  ./ 

freertos:
	@make -r -f Obj/BuildSet/Packages/freertos/V1.0.0/Makefile -j 12 -C  ./ 

minilibc:
	@make -r -f Obj/BuildSet/Packages/minilibc/V1.0.0/Makefile -j 12 -C  ./ 

mm:
	@make -r -f Obj/BuildSet/Packages/mm/V1.0.0/Makefile -j 12 -C  ./ 

td1601_evb:
	@make -r -f Obj/BuildSet/Packages/td1601_evb/V1.0.0/Makefile -j 12 -C  ./ 


Project_Build:
	@make -r -f Desktop_pet.mk -j 12 -C  ./ 

Project_PostBuild:
	@echo Executing Post Build commands ...
	@export BOARD_PATH="C:/Users/17297/Desktop/file/deskrob/boards/td1601_evb/v1.0" CDKPath="C:/Users/17297/AppData/Roaming/C-Sky/CDK" CDK_VERSION="V2.24.19" CHIP_PATH="C:/Users/17297/Desktop/file/deskrob/components/chips/chip_td1601/v1.0" CPU="E906FD" ProjectName="Desktop_pet" ProjectPath="C:/Users/17297/Desktop/file/deskrob/projects/Desktop_pet_LCD/" SOLUTION_PATH="C:/Users/17297/Desktop/file/deskrob/projects/Desktop_pet_LCD/" chip_td1601="V1.0.0" console="V1.0.0" csi="V1.0.0" freertos="V1.0.0" minilibc="V1.0.0" mm="V1.0.0" td1601_evb="V1.0.0" && "C:/Users/17297/Desktop/file/deskrob/projects/Desktop_pet_LCD/utilities/aft_build.sh"
	@echo Done


clean:
	@echo "----------Cleaning project:[ Desktop_pet - BuildSet ]----------"

