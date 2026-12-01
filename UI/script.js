
// Ubah tombol menjadi oranye setelah diklik.
var CATS=["Tas & Dompet","Kunci","Elektronik","Dokumen & Kartu","Pakaian & Aksesoris","Lainnya"];
var ST=["Belum Ditangani","Selesai"];
var NAMES=["Nadia Putri","Raka Pratama","Sinta Dewi","Bagas Wicaksono","Laras Ayu","Dimas Saputra"];
var D=[];
(function(){
 var big=[];
 big.forEach(function(r){D.push({id:r[0],name:r[1],cat:CATS[r[2]],type:r[3]=="H"?"hilang":"temuan",loc:r[4],date:r[5],status:r[6]==2?1:0,by:NAMES[r[0]%6],contact:"0812"+(10000000+r[0]*7919).toString().slice(0,8),
 desc:r[0]==24?"Dompet kulit berwarna cokelat tua dengan dua lipatan. Terdapat jahitan berwarna krem di bagian tepi dan goresan kecil pada sudut kanan bawah.":"Ciri umum: "+r[1].toLowerCase()+". Hubungi pelapor untuk mencocokkan ciri khusus.",
 hist:[{t:"Laporan dibuat",d:r[5]}]});});
})();
var BL=["Jan","Feb","Mar","Apr","Mei","Jun","Jul","Agu","Sep","Okt","Nov","Des"];
function fd(s){var p=s.split("-");return +p[2]+" "+BL[+p[1]-1]+" "+p[0]}
function esc(s){return String(s).replace(/[&<>"]/g,function(c){return{"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]})}
function pad(n){return String(n).padStart(3,"0")}
function mask(c){return c.indexOf("@")>-1?c.replace(/^(.).*(@.*)$/,"$1•••$2"):c.slice(0,4)+" •••• ••"+c.slice(-2)}
function badge(s){return '<span class="badge s'+s+'">'+ST[s]+'</span>'}
var V=document.getElementById("view"),flt={q:"",cat:"",st:"",tab:"all",page:1,route:""},formType="hilang",editId=null;
function toast(m){var t=document.createElement("div");t.className="toast";t.textContent=m;document.body.appendChild(t);setTimeout(function(){t.remove()},2200)}
function filtered(type){
 var q=flt.q.toLowerCase();
 return D.filter(function(d){
  var ty=type||(flt.tab=="all"?"":flt.tab);
  return(!ty||d.type==ty)&&(!flt.cat||d.cat==flt.cat)&&(flt.st===""||d.status==+flt.st)&&(!q||(d.name+" "+d.loc+" #"+pad(d.id)+" "+d.id).toLowerCase().indexOf(q)>-1)
 }).sort(function(a,b){return b.id-a.id});
}
function opts(arr,all,sel){return '<option value="">'+all+'</option>'+arr.map(function(a,i){return '<option value="'+(all.indexOf("status")>-1?i:esc(a))+'"'+(String(sel)===String(all.indexOf("status")>-1?i:a)&&sel!==""?" selected":"")+'>'+esc(a)+'</option>'}).join("")}
function filterBar(){return '<div class="bar"><input class="s" id="q" placeholder="Cari nama, lokasi, atau ID..." value="'+esc(flt.q)+'"><button class="btn p" id="go">Cari</button><select id="fc">'+opts(CATS,"Semua kategori",flt.cat)+'</select><select id="fs">'+opts(ST,"Semua status",flt.st)+'</select>'}
function bindBar(redraw){
 var q=document.getElementById("q");
 function apply(){flt.q=q.value;flt.page=1;redraw()}
 document.getElementById("go").onclick=apply;
 q.onkeydown=function(e){if(e.key=="Enter")apply()};
 document.getElementById("fc").onchange=function(e){flt.cat=e.target.value;flt.page=1;redraw()};
 document.getElementById("fs").onchange=function(e){flt.st=e.target.value;flt.page=1;redraw()};
 var r=document.getElementById("rs");if(r)r.onclick=function(){flt.q="";flt.cat="";flt.st="";flt.page=1;redraw()};
}
function pager(total,per,rerender){
 var pages=Math.max(1,Math.ceil(total/per)),p=Math.min(flt.page,pages),a=total?(p-1)*per+1:0,b=Math.min(total,p*per),h='<div class="pg"><span></span><div><button data-p="'+(p-1)+'"'+(p<2?" disabled":"")+'>Sebelumnya</button>';
 for(var i=1;i<=pages;i++)h+='<button class="num'+(i==p?" on":"")+'" data-p="'+i+'">'+i+"</button>";
 return h+'<button data-p="'+(p+1)+'"'+(p>=pages?" disabled":"")+'>→</button></div></div>';
}
function bindPager(redraw){document.querySelectorAll(".pg button").forEach(function(b){b.onclick=function(){flt.page=+b.dataset.p;redraw();window.scrollTo(0,0)}})}
function count(t){return D.filter(function(d){return!t||d.type==t}).length}

function pageAll(){
 var all=count(),h=count("hilang"),t=count("temuan"),s=D.filter(function(d){return d.status==1}).length;
 function draw(){
  var list=filtered(),p=Math.min(flt.page,Math.max(1,Math.ceil(list.length/6))),rows=list.slice((p-1)*6,p*6);
  document.getElementById("tbl").innerHTML=(rows.length?'<div class="tw"><table><thead><tr><th>Barang / Kategori</th><th>Jenis</th><th>Lokasi</th><th>Tanggal</th><th>Status</th><th style="text-align:center">Aksi</th></tr></thead><tbody>'+rows.map(function(d){return'<tr><td><b>'+esc(d.name)+'</b><small>'+esc(d.cat)+' · #'+pad(d.id)+'</small></td><td><span class="j '+(d.type=="hilang"?"red":"grn")+'">'+d.type.toUpperCase()+'</span></td><td>'+esc(d.loc)+'</td><td style="color:var(--mut)">'+fd(d.date)+'</td><td>'+badge(d.status)+'</td><td style="text-align:center"><a class="btn sm" href="#detail-'+d.id+'">Lihat detail</a></td></tr>'}).join("")+'</tbody></table></div>':'<div class="empty">Tidak ada laporan yang cocok.</div>')+pager(list.length,6);
  bindPager(draw);
  document.querySelectorAll(".tabs button").forEach(function(b){b.className=b.dataset.t==flt.tab?"on":"";var n=b.dataset.t=="all"?all:count(b.dataset.t);b.querySelector("em").textContent=count(b.dataset.t=="all"?"":b.dataset.t)});
 }
 V.innerHTML='<div class="top"><div><h1>Dashboard</h1></div><a class="btn p" href="#tambah">+ &nbsp;Tambah laporan</a></div>'+
 '<div class="stats"><div class="card stat"><small>Total laporan</small><div><strong>'+all+'</strong></div></div><div class="card stat"><small>Barang Hilang</small><div><strong class="red">'+h+'</strong></div></div><div class="card stat"><small>Barang Temuan</small><div><strong class="grn">'+t+'</strong></div></div><div class="card stat"><small>Selesai</small><div><strong class="grn">'+pad(s).slice(1)+'</strong></div></div></div>'+
 '<div class="card"><div class="top" style="margin:0"><h2 style="font-size:19px">Daftar laporan</h2></div>'+filterBar()+'<button class="btn" id="rs">Reset</button></div><div class="tabs"><button data-t="all">Semua laporan <em class="cnt" style="font-style:normal"></em></button><button data-t="hilang">Hilang <em style="font-style:normal"></em></button><button data-t="temuan">Temuan <em style="font-style:normal"></em></button><span>Terbaru lebih dulu</span></div><div id="tbl"></div></div>'+
 '';
 document.querySelectorAll(".tabs button").forEach(function(b){b.onclick=function(){flt.tab=b.dataset.t;flt.page=1;draw()}});
 bindBar(draw);draw();
}

function pageType(type){
 var H=type=="hilang",lab=H?"Terakhir terlihat":"Ditemukan di";
 function draw(){
  var list=filtered(type),p=Math.min(flt.page,Math.max(1,Math.ceil(list.length/6))),rows=list.slice((p-1)*6,p*6);
  document.getElementById("cards").innerHTML=(rows.length?'<div class="grid2">'+rows.map(function(d){return'<div class="card rc"><div class="h"><div><b>'+esc(d.name)+'</b><small>'+esc(d.cat)+'</small></div>'+badge(d.status)+'</div><dl><dt>'+lab+'</dt><dd>'+esc(d.loc)+'</dd><dt>Tanggal</dt><dd>'+fd(d.date)+'</dd></dl><div class="f"><span>Laporan #'+pad(d.id)+'</span><a class="lnk" href="#detail-'+d.id+'">Lihat detail →</a></div></div>'}).join("")+'</div>':'<div class="card empty">Tidak ada laporan yang cocok.</div>')+pager(list.length,6);
  document.getElementById("info").textContent="Menampilkan "+rows.length+" dari "+list.length+" laporan · Terbaru lebih dulu";
  bindPager(draw);
 }
 V.innerHTML='<div class="top"><div><h1>'+(H?"Barang Hilang":"Barang Temuan")+'</h1></div><a class="btn p" href="#tambah'+(H?"":"-temuan")+'">+ &nbsp;'+(H?"Laporkan kehilangan":"Laporkan temuan")+'</a></div>'+
 
 '<div class="card" style="padding:16px 18px;margin-bottom:16px">'+filterBar()+'</div><div class="row" style="margin:0"><small id="info"></small><button class="lnk" id="rs">Reset filter</button></div></div><div id="cards"></div>'+
 '';
 var bar=V.querySelector(".bar");bar.parentNode.style.marginBottom="0";bar.style.margin="0 0 10px";
 bindBar(draw);draw();
}

function pageDetail(id){
 var d=D.filter(function(x){return x.id==id})[0];
 if(!d){V.innerHTML='<a class="back" href="#semua">← Kembali ke semua laporan</a><div class="card empty">Laporan tidak ditemukan.</div>';return}
 V.innerHTML='<a class="back" href="#semua">← &nbsp;Kembali ke semua laporan</a><div class="top"><div><h1>'+esc(d.name)+'</h1><p class="sub">Laporan #'+pad(d.id)+' · Dibuat pada '+fd(d.date)+'</p></div><div style="display:flex;gap:10px;flex-wrap:wrap"><button class="btn dng" id="dl">Hapus laporan</button><a class="btn" href="#edit-'+d.id+'">Edit laporan</a></div></div>'+
 '<div class="cols"><div><div class="card"><div style="display:flex;justify-content:space-between"><h2>Informasi barang</h2><span class="chip '+(d.type=="hilang"?"hl":"tm")+'">'+d.type.toUpperCase()+'</span></div><div class="kv"><div><small>Kategori</small><b>'+esc(d.cat)+'</b></div><div><small>Tanggal '+(d.type=="hilang"?"kehilangan":"penemuan")+'</small><b>'+fd(d.date)+'</b></div><div><small>Lokasi '+(d.type=="hilang"?"terakhir":"penemuan")+'</small><b>'+esc(d.loc)+'</b></div><div><small>ID laporan</small><b>#'+pad(d.id)+'</b></div></div><div class="desc"><b>Deskripsi barang</b><p>'+esc(d.desc)+'</p><p class="m">'+(d.type=="hilang"?"Jika menemukan barang dengan ciri serupa, silakan hubungi pelapor.":"Cocokkan ciri khusus bersama pemilik sebelum menyerahkan barang.")+'</p></div></div>'+
 '<div class="card"><h2>Informasi pelapor</h2><div class="row" style="align-items:center;margin-top:20px"><div style="display:flex;gap:70px;flex-wrap:wrap"><div><small>Nama pelapor</small><b style="font-weight:500;font-size:15px">'+esc(d.by)+'</b></div><div><small>Kontak</small><b style="font-weight:500;font-size:15px">'+esc(mask(d.contact))+'</b></div></div><button class="btn p" id="ct" style="padding:12px 30px">Hubungi pelapor</button></div></div></div>'+
 '<div><div class="card"><h2>Status penanganan</h2><div style="margin:12px 0 14px" id="cur">'+badge(d.status)+'</div><p style="color:var(--mut);margin:0 0 18px;font-size:13.5px">'+["Laporan tercatat dan menunggu tindak lanjut.","Barang sudah kembali dan penanganan laporan selesai."][d.status]+'</p><div class="fld" style="margin:0 0 14px"><label>Ubah status</label><select id="ss">'+ST.map(function(s,i){return'<option value="'+i+'"'+(i==d.status?" selected":"")+'>'+s+'</option>'}).join("")+'</select></div><button class="btn p" id="sv" style="width:100%;padding:13px">Simpan status</button></div>'+
 '<div class="card"><h2>Riwayat laporan</h2>'+d.hist.map(function(h,i){return'<div class="hist"><span>'+pad(i+1).slice(1)+'</span><div><b>'+esc(h.t)+'</b><small>'+fd(h.d)+(i==0?" • "+esc(d.by):"")+'</small></div></div>'}).join("")+(d.hist.length<2?'<hr style="margin:16px 0"><small style="color:var(--mut);font-size:14px">Belum ada pembaruan status.</small>':"")+'</div></div></div>'+
 '';
 document.getElementById("ct").onclick=function(){toast("Kontak disamarkan pada pratinjau ini")};
 document.getElementById("dl").onclick=function(){
  var m=document.createElement("div");m.className="mo";
  m.innerHTML='<div class="md"><h2>Hapus laporan ini?</h2><p>Laporan #'+pad(d.id)+' – '+esc(d.name)+' akan dihapus permanen dan tidak bisa dikembalikan.</p><div><button class="btn" id="mc">Batal</button><button class="btn dg" id="mk">Ya, hapus</button></div></div>';
  document.body.appendChild(m);
  m.onclick=function(e){if(e.target==m)m.remove()};
  document.getElementById("mc").onclick=function(){m.remove()};
  document.getElementById("mk").onclick=function(){D.splice(D.indexOf(d),1);m.remove();toast("Laporan dihapus");location.hash="semua"};
 };
 document.getElementById("sv").onclick=function(){
  var n=+document.getElementById("ss").value;if(n==d.status){toast("Status tidak berubah");return}
  d.status=n;d.hist.push({t:"Status diubah menjadi "+ST[n],d:new Date().toISOString().slice(0,10)});toast("Status disimpan");pageDetail(id);
 };
}

function pageForm(type,edit){
 var d=edit?D.filter(function(x){return x.id==edit})[0]:null;editId=d?d.id:null;formType=d?d.type:type;
 function t(){return'<button type="button" class="type'+(formType=="hilang"?" on":"")+'" data-t="hilang"><b>Barang Hilang <i>Dipilih</i></b></button><button type="button" class="type'+(formType=="temuan"?" on":"")+'" data-t="temuan"><b>Barang Temuan <i>Dipilih</i></b></button>'}
 function f(k,l,ph,v,ty){return'<div class="fld"><label>'+l+'</label><input id="f_'+k+'" type="'+(ty||"text")+'" placeholder="'+ph+'" value="'+esc(v||"")+'"><div class="err">Wajib diisi</div></div>'}
 V.innerHTML='<a class="back" href="#semua">← &nbsp;Kembali ke semua laporan</a><div class="top"><div><h1>'+(d?"Edit laporan":"Buat laporan baru")+'</h1></div></div>'+
 '<div class="cols"><div class="card"><h2>Informasi barang</h2><div class="fld" style="margin-top:14px"><label>Jenis laporan</label><div class="types" id="ty">'+t()+'</div></div>'+
 f("name","Nama barang","Contoh: Dompet kulit cokelat",d&&d.name)+
 '<div class="two"><div class="fld"><label>Kategori</label><select id="f_cat"><option value="">Pilih kategori barang</option>'+CATS.map(function(c){return'<option'+(d&&d.cat==c?" selected":"")+'>'+esc(c)+'</option>'}).join("")+'</select><div class="err">Wajib dipilih</div></div>'+f("date","Tanggal kehilangan / penemuan","",d&&d.date,"date")+'</div>'+
 '<div class="fld"><label>Deskripsi barang</label><textarea id="f_desc" rows="4" placeholder="Tuliskan warna, merek, ciri khusus, dan kronologi singkat.">'+esc(d?d.desc:"")+'</textarea><div class="err">Wajib diisi</div></div>'+
 f("loc","Lokasi kehilangan / penemuan","Contoh: Perpustakaan pusat, lantai 2",d&&d.loc)+
 '<hr style="margin:24px 0 0"><h2 style="margin-top:20px;font-size:17px">Informasi pelapor</h2><div class="two">'+f("by","Nama pelapor","Masukkan nama lengkap",d&&d.by)+f("contact","Kontak","Nomor telepon atau email aktif",d&&d.contact)+'</div>'+
 '<div class="actions"><small>Periksa kembali informasi sebelum mengirim.</small><div><button class="btn" id="bt" style="padding:12px 26px">Batal</button><button class="btn p" id="kr" style="padding:12px 26px">'+(d?"Simpan perubahan":"Kirim laporan")+'</button></div></div></div>'+
 '<div><div class="card mint"><h2>Catatan</h2><p>Isi informasi dengan benar</p></div></div></div>';
 document.querySelectorAll("#ty .type").forEach(function(b){b.onclick=function(){formType=b.dataset.t;document.getElementById("ty").innerHTML=t();pageFormBind()}});
 function pageFormBind(){document.querySelectorAll("#ty .type").forEach(function(b){b.onclick=function(){formType=b.dataset.t;document.getElementById("ty").innerHTML=t();pageFormBind()}})}
 document.getElementById("bt").onclick=function(){location.hash=d?"detail-"+d.id:"semua"};
 document.getElementById("kr").onclick=function(){
  var ids=["name","cat","date","desc","loc","by","contact"],ok=true,v={};
  ids.forEach(function(k){var e=document.getElementById("f_"+k);v[k]=e.value.trim();var bad=!v[k];e.classList.toggle("bad",bad);if(bad)ok=false});
  if(!ok){toast("Lengkapi semua kolom");return}
  if(d){d.name=v.name;d.cat=v.cat;d.date=v.date;d.desc=v.desc;d.loc=v.loc;d.by=v.by;d.contact=v.contact;d.type=formType;d.hist.push({t:"Laporan diperbarui",d:new Date().toISOString().slice(0,10)});toast("Perubahan disimpan");location.hash="detail-"+d.id}
  else{var n=Math.max.apply(null,D.map(function(x){return x.id}).concat([0]))+1;D.push({id:n,name:v.name,cat:v.cat,type:formType,loc:v.loc,date:v.date,status:0,by:v.by,contact:v.contact,desc:v.desc,hist:[{t:"Laporan dibuat",d:v.date}]});toast("Laporan terkirim");location.hash="detail-"+n}
 };
}

function pageGuide(){
 var steps=[["Pilih jenis laporan","Pilih jenis laporan yang sesuai."],["Lengkapi detail barang","Isi nama, kategori, ciri, lokasi, dan tanggal barang."],["Tambahkan kontak pelapor","Masukkan kontak aktif dan hindari data pribadi sensitif."],["Kirim dan pantau laporan","Periksa data, kirim laporan, lalu pantau statusnya."]];
 var faq=[["Bisakah laporan diedit?","Bisa. Buka detail laporan, lalu pilih Edit laporan."],["Apa yang dilakukan jika barang kembali?","Ubah status laporan menjadi Selesai."]];
 V.innerHTML='<div class="top" style="margin-bottom:20px"><div><h1>Panduan pelaporan</h1><p class="sub">Cara membuat laporan.</p></div></div><div class="banner big" style="padding:24px 26px"><div><b style="font-size:21px;font-weight:600;margin-bottom:6px">Cara membuat laporan</b><span>Isi data barang, lokasi, dan kontak pelapor.</span></div><a class="btn p" href="#tambah" style="padding:12px 28px">+ &nbsp;Buat laporan</a></div>'+
 '<div class="cols"><div><div class="card"><h2>Cara membuat laporan</h2><small style="color:var(--mut)"></small><div style="margin-top:10px">'+steps.map(function(s,i){return'<div class="step"><i>0'+(i+1)+'</i><div><b>'+s[0]+'</b><p>'+s[1]+'</p></div></div>'}).join("")+'</div></div><div class="card"><h2>Pertanyaan umum</h2><div style="margin-top:8px">'+faq.map(function(q,i){return'<div class="faq'+(i==0?" open":"")+'"><button>'+q[0]+'<span>'+(i==0?"−":"+")+'</span></button><p>'+q[1]+'</p></div>'}).join("")+'</div></div></div>'+
 '<div><div class="card"><h2>Utamakan keamanan</h2><div class="tip"><b>Jaga informasi pribadi</b><p></p></div><div class="tip"><b>Cocokkan ciri khusus</b><p>Minta penjelasan ciri barang sebelum menyerahkannya.</p></div><div class="tip"><b>Pilih tempat yang aman</b><p>Lakukan serah terima di area publik atau melalui petugas setempat.</p></div></div>'+
 '<div class="card" style="margin-top:20px"><h2>Kenali status laporan</h2>'+["Laporan tercatat, tetapi belum ditindaklanjuti.",""].map(function(t,i){return'<div style="margin-top:18px">'+badge(i)+'<p style="margin:8px 0 0;color:var(--mut);font-size:13px">'+t+'</p></div>'}).join("")+'</div></div></div>';
 V.querySelectorAll(".faq button").forEach(function(b){b.onclick=function(){var f=b.parentNode,o=f.classList.toggle("open");b.lastChild.textContent=o?"−":"+"}});
}

var NAV1=[["semua","Dashboard"],["hilang","Hilang"],["temuan","Temuan"]];
function route(){
 var h=location.hash.slice(1)||"semua",base=h.split("-")[0],on=h;
 var crumbs={semua:"Dashboard",hilang:"Barang Hilang",temuan:"Barang Temuan",panduan:"Panduan",tambah:"Tambah laporan",detail:"Detail laporan",edit:"Edit laporan"};
 if(!crumbs[base]){h="semua";base="semua"}
 if(flt.route!=base&&base!="tambah"&&base!="edit"){if(base!="semua"||flt.route=="")flt.q=flt.q}
 if(flt.route!=base){var keep=false;if(!keep){flt.q="";flt.cat="";flt.st=""}flt.page=1;if(base!="semua")flt.tab="all"}
 flt.route=base;
 var cur=base=="detail"||base=="tambah"||base=="edit"?"semua":base;
 document.getElementById("nav1").innerHTML=NAV1.map(function(n){return'<a href="#'+n[0]+'" class="'+(n[0]==cur?"on":"")+'">'+n[1]+(n[0]=="semua"?'<span class="cnt">'+D.length+"</span>":"")+"</a>"}).join("");
 document.getElementById("nav2").innerHTML='<a href="#panduan" class="'+(cur=="panduan"?"on":"")+'">Panduan</a>';
 document.getElementById("crumb").innerHTML='Ruang kerja<i>/</i><b>'+crumbs[base]+"</b>";
 document.title="LOST & FOUND";
 window.scrollTo(0,0);
 if(base=="semua")pageAll();
 else if(base=="hilang"||base=="temuan")pageType(base);
 else if(base=="panduan")pageGuide();
 else if(base=="detail")pageDetail(h.split("-")[1]);
 else if(base=="edit")pageForm("hilang",h.split("-")[1]);
 else if(base=="tambah")pageForm(h=="tambah-temuan"?"temuan":"hilang");
}
window.addEventListener("hashchange",route);
route();
