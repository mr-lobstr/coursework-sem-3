CC=g++
CFLAGS= -c -g -std=c++17
LDFLAGS= -lm -lboost_system -lboost_url -lpqxx

OBJDIR=obj
SRCDIR=server/src
EXECUTABLE=back

SOURCES=main.cpp\
	routes.cpp\
	authorization_methods.cpp\
	$(SRCDIR)/app.cpp\
	$(SRCDIR)/config.cpp\
	$(SRCDIR)/data_as_json.cpp\
	$(SRCDIR)/data_as_row.cpp\
	$(SRCDIR)/data_view.cpp\
	$(SRCDIR)/endpoint.cpp\
	$(SRCDIR)/entity_table.cpp\
	$(SRCDIR)/handle_process.cpp\
	$(SRCDIR)/handler.cpp\
	$(SRCDIR)/listener.cpp\
	$(SRCDIR)/logger.cpp\
	$(SRCDIR)/path_parameters.cpp\
	$(SRCDIR)/queries.cpp\
	$(SRCDIR)/query_base.cpp\
	$(SRCDIR)/request_context.cpp\
	$(SRCDIR)/request.cpp\
	$(SRCDIR)/resolver.cpp\
	$(SRCDIR)/response.cpp\
	$(SRCDIR)/roles.cpp\
	$(SRCDIR)/router.cpp\
	$(SRCDIR)/server.cpp\
	$(SRCDIR)/session_http.cpp\
	$(SRCDIR)/transaction.cpp\
	$(SRCDIR)/url_parameters.cpp\
	$(SRCDIR)/user.cpp\
	$(SRCDIR)/utils.cpp

OBJECTS=$(SOURCES:.cpp=.o)

all: make_obj $(EXECUTABLE)

make_obj:
	mkdir -p ./obj

$(EXECUTABLE): $(OBJECTS) 
	$(CC) $(OBJDIR)/*.o -o $@ $(LDFLAGS)

.cpp.o:
	$(CC) $(CFLAGS)  $< -o $(OBJDIR)/$(notdir $@)