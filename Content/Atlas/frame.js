// WGS84 local tangent approximation. Valid inside the site's configured extent.
function siteFrame(latitude,longitude){
 if(!Number.isFinite(latitude)||!Number.isFinite(longitude)||Math.abs(latitude)>=89||Math.abs(longitude)>180)
  throw Error("Недопустимое начало координат площадки");
 const rad=Math.PI/180,a=6378137,e2=6.6943799901413165e-3;
 const phi=latitude*rad,denom=1-e2*Math.sin(phi)**2;
 const east=a*Math.cos(phi)*rad/Math.sqrt(denom);
 const north=a*(1-e2)*rad/Math.pow(denom,1.5);
 const wrap=x=>((x+180)%360+360)%360-180;
 return {x:lon=>wrap(lon-longitude)*east,y:lat=>(lat-latitude)*north,
         lon:x=>wrap(longitude+x/east),lat:y=>latitude+y/north};
}
