#pragma once
#include <vector>
#include <string>
#include "Models.h"

const std::vector<City>& cityList();            // 30 kota (bandara & stasiun)
std::vector<std::string> cityNameList();        // nama saja
std::vector<Ticket> buildTickets();             // 200+ tiket (terurut menurut ID)
