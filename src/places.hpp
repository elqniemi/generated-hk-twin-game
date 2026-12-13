#pragma once
struct Place{
 string code,name,zh,kind;
 float x,z,yaw,pitch;
 int weather,floor=-99;
 float altitude=0;
};
const array<Place,12> places={{
 {"mong-kok","Mong Kok","旺角","Street",549.8f,-104.f,3.f,.089f,0},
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
}};
