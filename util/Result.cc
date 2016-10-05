#include "Result.hh"

ICE::Result::Result(bool v) : valid_(v) 
{}

ICE::Result::Result(const Result& r) 
{
	valid_ = r.valid_;
}

ICE::Result::~Result() 
{}

bool ICE::Result::isValid() const 
{
	return valid_;
}
