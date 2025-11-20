compiler=g++
flags= -c -g -std=c++17
libs= -lm -lboost_system -lboost_url -lpqxx -lssl -lcrypto
paths= -I../
result=backend

sources_dir=sources
headers_dir=headers
objects_dir=obj

other_sources=main.cpp

sources=$(wildcard $(sources_dir)/*.cpp) $(other_sources)
headers=$(wildcard $(headers_dir)/*.hpp)
objects=$(addprefix $(objects_dir)/,$(sources:.cpp=.o))


$(result): $(objects)
	$(compiler) $^ -o ./$(result) $(libs)

$(objects_dir)/%.o: %.cpp $(headers)
	@mkdir -p $(dir $@)
	$(compiler) $(flags) $(paths) $< -o $@

