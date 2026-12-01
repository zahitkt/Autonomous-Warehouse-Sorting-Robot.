CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LIBS     = -lsfml-graphics -lsfml-window -lsfml-system
OBJS     = main.o warehouse.o utils.o render.o

warehouse_robot: $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f *.o warehouse_robot
