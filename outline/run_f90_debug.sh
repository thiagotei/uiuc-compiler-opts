#!/bin/bash

#./outline -rose:outline:enable_debug -rose:outline:enable_classic -rose:outline:new_file ../../roseOutlineTest/mm.f90
./outline -rose:outline:temp_variable -rose:outline:enable_liveness   -rose:outline:enable_debug -rose:outline:new_file ../../roseOutlineTest/mm.f90 #NOT WORKING
#./outline -rose:outline:parameter_wrapper -rose:outline:enable_debug -rose:outline:new_file ../../roseOutlineTest/mm.f90 NOT WORKING
#./outline -rose:outline:structure_wrapper -rose:outline:enable_debug -rose:outline:new_file ../../roseOutlineTest/mm.f90 NOT WORKING 
#./outline -rose:outline:temp_variable  -rose:outline:enable_debug -rose:outline:new_file ../../roseOutlineTest/mm.f90 NOT WORKING 
#./outline   -rose:outline:enable_debug -rose:outline:new_file ../../roseOutlineTest/mm.f90 
