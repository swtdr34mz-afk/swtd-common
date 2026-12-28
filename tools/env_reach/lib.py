import ctypes as C,numpy as np,os
HERE=os.path.dirname(os.path.abspath(__file__))
class Eng:
    def __init__(s,k):
        s.k=k;L=s.L=C.CDLL(f'{HERE}/work/so/{k}.so')
        for f in('pid','pname'):getattr(L,f).restype=C.c_char_p
        for f in('plo','phi','xdef'):getattr(L,f).restype=C.c_float
        L.setp.argtypes=[C.c_int,C.c_float];L.on.argtypes=[C.c_int,C.c_float]
        s.n=L.np();s.ids=[(L.pid(i)or b'?').decode()for i in range(s.n)];s.names=[(L.pname(i)or b'?').decode()for i in range(s.n)]
        s.lo=[L.plo(i)for i in range(s.n)];s.hi=[L.phi(i)for i in range(s.n)];s.df=[L.xdef(i)for i in range(s.n)]
    def render(s,sec):
        N=int(sec*48000)//64*64;l=np.zeros(N,np.float32);r=np.zeros(N,np.float32)
        for i in range(0,N,64):s.L.render(l[i:].ctypes.data_as(C.c_void_p),r[i:].ctypes.data_as(C.c_void_p),64)
        return (l+r)/2
