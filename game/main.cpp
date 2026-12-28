#include "../engine/Application.h"

int main() {
	Application application;
	if (!application.init()){
		application.clean();
		return 1;
	}
	application.run();
	application.clean();
	return 0;
}