compiler=g++
flags= -c -g -std=c++17
libs= -lm -lboost_system -lboost_url -lpqxx -lssl -lcrypto
paths= -I../
result=back

sources_dir=server/src
headers_dir=server/headers
objects_dir=obj

other_sources=\
	authorization_methods.cpp\
	rights.cpp\
	routes.cpp\
	auth.cpp\
	main.cpp

other_headers=\
	rights.hpp\
	authorization_methods.hpp

sources=$(wildcard $(sources_dir)/*.cpp) $(other_sources)
headers=$(wildcard $(headers_dir)/*.hpp) $(other_headers)
objects=$(addprefix $(objects_dir)/,$(sources:.cpp=.o))


$(result): $(objects)
	$(compiler) $^ -o ./$(result) $(libs)

$(objects_dir)/%.o: %.cpp $(headers)
	@mkdir -p $(dir $@)
	$(compiler) $(flags) $(paths) $< -o $@

