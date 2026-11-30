#include "Parser.hpp"

template <typename T>
Field<T>::Field() : _isSet(false), _value() {}

template <typename T>
Field<T>::Field(const T &value) : _isSet(false), _value(value) {}

template <typename T>
void	Field<T>::SetValue(const T &value)
{
	_isSet = true;
	_value = value;
}

template <typename T>
bool	Field<T>::GetIsSet() const
{
	return (_isSet);
}

template <typename T>
const T&	Field<T>::GetValue() const
{
	return (_value);
}

template <typename T>
T&	Field<T>::GetValue()
{
	return (_value);
}
