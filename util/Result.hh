
#ifndef Result_UIUC
#define Result_UIUC

namespace ICE 
{

	class Result {
		private:
			bool valid_;

		public:
			Result (bool v); //! Sets all fields to 0
			Result (const Result&); //! Copy constructor.
			~Result (); //! Shallow; does not delete fields.
			bool isValid() const;
	};
}


#endif
