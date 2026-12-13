#pragma once
#include "mesh.hpp"
#include "macchina_bar_fittings.hpp"
#include "macchina_bar_cabinets.hpp"
#include "macchina_bar_stock.hpp"
#include "macchina_bar_espresso.hpp"
#include "macchina_bar_roastery.hpp"
#include "macchina_bar_glassware.hpp"
#include "macchina_bar_register.hpp"
#include "macchina_bar_service.hpp"

namespace macchina {
inline void bar(Mesh&m){
 bar_detail::servingCounter(m);
 bar_detail::rearCounter(m);
 bar_detail::shelves(m);
 bar_detail::espresso(m);
 bar_detail::backBar(m);
 bar_detail::rotary(m);
 bar_detail::registerArea(m);
 bar_detail::service(m);
 bar_detail::stools(m);
 for(float s:{-1.f,1.f})bar_detail::speaker(m,s);
}
}
