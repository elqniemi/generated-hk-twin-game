#pragma once
struct Place{
 string code,name,zh,kind;
 float x,z,yaw,pitch;
 int weather,floor=-99;
 float altitude=0;
};
// This street approach is also a direct launch point. The illustrated
// places atlas stays in its existing 5 by 4 order for saved destinations.
const Place sevenEleven{"seven","7-Eleven","旺角","Store",508.377f,-19.7887f,1.38108528f,.145f,5};
// Align the initial jog with the surveyed brick pavement past the bus
// stop. The road and the neighbouring shop doors remain in view.
const Place mongKokStreet{"mong-kok","Mong Kok","旺角","Street",552.32f,-104.f,2.949f,.104f,5};
const array<Place,20> places={{
 mongKokStreet,
 {"braemar","Braemar Hill","寶馬山","Trail",3397.8f,4149.3f,-.58f,.03f,1},
 {"lugard","Lugard Road","盧吉道","Lookout",-1833.3f,4522.2f,.93f,-.144f,1},
 {"harbour","Victoria Harbour","維多利亞港","Drone",357,2979,-2.45f,.103f,4,-99,25},
 {"mikiki","Mikiki","新蒲崗","Mall",3406.1426f,-1662.5394f,-2.0074f,0,1,0},
 {"dragon","Dragon Centre","西九龍中心","Food court",-462.1935f,-1384.6583f,-2.4466f,0,4,8},
 {"office","Central Government Offices","政府總部","Office",56.1039f,4277.084f,-1.3188f,0,1,3},
 {"home","Sincere House","先施大廈","Residence",631.5806f,-114.0911f,-1.7624f,0,4,1},
 {"peak","Victoria Peak","太平山","Pavilion",-1422.f,5317.62f,.49f,-.17f,4},
 {"cecil","Sir Cecil's Ride","金督馳馬徑","Woodland",4284.4f,4163.3f,.45f,.02f,1},
 {"summit","Red Incense Burner Summit","紅香爐峰","Lookout",3335.9f,4064.7f,-1.12f,-.13f,4},
 {"train","Tsuen Wan Line","荃灣綫","On board",0,0,.13f,-.012f,0},
 {"macchina","Macchina","灣仔  ·  中怡大廈","Café",1461.58f,4312.69f,2.84155f,.009f,1},
 {"court","Victoria Park","維多利亞公園","Park",2525,4005,-.619f,-.076f,1},
 {"wheel","Observation Wheel","香港摩天輪","Ride",-303,3429,-2.75f,.077f,4,-99,7.12f},
 {"clock","Tsim Sha Tsui","尖沙咀","Night",574,2867,-.844f,.138f,2,-99,6.05f},
 {"lkf","Lan Kwai Fong","蘭桂坊","Central",-929.593f,4197.261f,-2.065f,.368f,2},
 {"times-square","Times Square","時代廣場","Causeway Bay",1870.32f,4435.28f,-2.95f,.283f,2},
 {"temple-street","Temple Street","廟街","Market",529.8f,1504.15f,.245f,.232f,2},
 {"choi-hung","Choi Hung Estate","彩虹邨","Rooftop",4389.775f,-1724.598f,.9841f,.167f,1},
}};
