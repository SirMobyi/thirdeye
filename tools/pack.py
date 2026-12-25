import base64,json,os,sys
sys.path.insert(0,os.path.dirname(__file__))
import ragas
ragas.header('src/raga.h');b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
s=open('src/ui.html').read().replace('@@F0@@',b('assets/archivo-500.woff2')).replace('@@F1@@',b('assets/archivo-600.woff2')).replace('@@RAGAS@@',json.dumps(ragas.rows()))
os.makedirs('build',exist_ok=True);open('build/ui.html','w').write(s);print(len(s))
