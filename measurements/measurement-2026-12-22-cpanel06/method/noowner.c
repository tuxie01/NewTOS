/* an AES that answers TRUE to wind_get(WF_OWNER = 20) without knowing it and writes nothing */
short __real_mt_wind_get(short,short,short*,short*,short*,short*,short*);
short __wrap_mt_wind_get(short h,short f,short*a,short*b,short*c,short*d,short*g)
{ if(f==20) return 1; return __real_mt_wind_get(h,f,a,b,c,d,g); }
