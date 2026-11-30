#ifndef PARSER_HPP
# define PARSER_HPP

# include <string>
# include <vector>
# include <map>

# include "types.hpp"

template <typename T>
class	Field
{
	private:
		bool	_isSet;
		T		_value;
	public:
		Field();
		Field(const T &value);

		void			SetValue(const T &value);

		bool			GetIsSet() const;
		const T&		GetValue() const;
		T&				GetValue();
};

# include "Parser.tpp"

typedef struct s_location
{
	s_location();

	Field<std::string>						path;
	Field<std::vector<std::string> >		extensions;
	Field<std::vector<std::string> >		allow_methods;
	Field<std::pair<int, std::string> >		redirection;
	Field<std::string>						root;
	Field<bool>								autoindex;
	Field<uint32>							client_max_body_size;
	Field<std::string>						index;
	Field<bool>								sendfile;
	Field<std::string>						cgi_pass;

}	t_location;

typedef struct s_config
{
	s_config();

	Field<uint32>							host;
	Field<uint16>							listen;
	Field<std::string>						index;
	Field<uint32>							client_max_body_size;
	Field<std::map<uint16, std::string> >	error_page;
	Field<std::string>						root;
	std::vector<t_location>					locations;

}	t_config;

std::vector<t_config>	Parser(const std::string &config_name);

#endif
