from pathlib import Path
import hashlib, shutil
root=Path('repo/engine/android/app/src/main')
m=root/'AndroidManifest.xml'
if 'package="com.plum.se64.aimqa"' not in m.read_text() or 'AimImportActivity' in m.read_text():
    raise SystemExit("A fresh, isolated QA copy is required")
j=root/'java/com/plum/se64'
for name in ('AimImport.java', 'AimImportActivity.java'):
    shutil.copyfile(Path(__file__).with_name(name), j/name)
(j/'AimPin.java').write_text('package com.plum.se64; final class AimPin { static final String SHA="'+hashlib.sha256(Path('parts/index').read_bytes()).hexdigest()+'"; }')
m.write_text(m.read_text().replace('</application>','''    <activity android:name="com.plum.se64.AimImportActivity" android:exported="true" android:process=":launcher" android:screenOrientation="landscape" android:launchMode="singleTask" />
    </application>'''))
for name in ['Se64Activity','Se64LauncherActivity']:
 p=j/(name+'.java')
 p.write_text(p.read_text().replace('Se64PlayerProfile.prepare(filesDir, "default")','Se64PlayerProfile.prepare(filesDir, "aim26")').replace('profiles/default','profiles/aim26').replace('getSharedPreferences("se64", MODE_PRIVATE).getString("playerProfile", "default")','"aim26"'))
for folder,text in [('values',['Checking QA storage…','Importing part %1$d of %2$d','Import complete. Reopen the QA launcher.','Import paused. Check storage and the transfer log.']),('values-de',['QA-Speicher wird geprüft…','Importiere Teil %1$d von %2$d','Import abgeschlossen. QA-Launcher erneut öffnen.','Import angehalten. Speicher und Übertragungsprotokoll prüfen.']),('values-b+zh+Hans',['正在检查测试存储空间…','正在导入第 %1$d 部分，共 %2$d 部分','导入完成，请重新打开测试启动器。','导入暂停，请检查存储空间和传输日志。'])]:
 p=root/'res'/folder/'strings.xml'
 p.write_text(p.read_text().replace('</resources>',''.join('    <string name="aim_'+k+'">'+v+'</string>\n' for k,v in zip(['check','part','done','failed'],text))+'</resources>'))
