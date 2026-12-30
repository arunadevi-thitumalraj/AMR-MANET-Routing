set -eu
D=$(python -c 'import importlib.util; print(next(iter(importlib.util.find_spec("ns3").submodule_search_locations)))')
g++ -std=c++20 -O3 model.cpp -o model
g++ -std=c++20 -O2 wifi.cpp -I"$D/include" -L"$D/lib64" -Wl,-rpath,"$D/lib64" $(for x in aodv olsr dsdv dsr applications wifi mobility propagation internet network core;do echo -lns3.44-$x; done) -o wifi
g++ -std=c++20 -O2 pilot/wifi.cpp -I"$D/include" -L"$D/lib64" -Wl,-rpath,"$D/lib64" $(for x in aodv olsr dsdv dsr applications wifi mobility propagation internet network core;do echo -lns3.44-$x; done) -o pilot_test
g++ -std=c++20 -O2 ack/wifi.cpp -I"$D/include" -L"$D/lib64" -Wl,-rpath,"$D/lib64" $(for x in aodv olsr dsdv dsr applications wifi mobility propagation internet network core;do echo -lns3.44-$x; done) -o ack_test
