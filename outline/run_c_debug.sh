#!/bin/bash

#./outline -rose:outline:enable_debug -rose:outline:enable_classic -rose:outline:new_file ../../roseOutlineTest/mm.c
#./outline -rose:outline:parameter_wrapper -rose:outline:new_file ../../roseOutlineTest/mm.c
#./outline -rose:outline:structure_wrapper -rose:outline:new_file ../../roseOutlineTest/mm.c NOT WORK WITH SEP FILE
#./outline -rose:outline:temp_variable  -rose:outline:new_file ../../roseOutlineTest/mm.c
./outline -rose:outline:newFileName xpacc -rose:outline:temp_variable -rose:outline:enable_liveness  ../../roseOutlineTest/mm.c
