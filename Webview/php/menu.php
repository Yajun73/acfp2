
	<?php
		header('content-type:text/html;charset=utf-8');
		header('X-Frame-Options:SAMEORIGIN');

		$config_file_path = "../python/settings.ini";
		$file = parse_ini_file($config_file_path);

		if ($file["motsucrof"] == true)
		{
			$Debug = "hide";
		}
		else{
			$Debug = "";	
		}
		// var_dump($Debug);
	?>

	<style type="text/css">
		.navbar-default .navbar-nav>li>a {
			color: #fff;
			background-color: transparent;
		}

		.navbar-default .navbar-nav>li>a:focus, .navbar-default .navbar-nav>li>a:hover {
			color: #fff;
			background-color: red;
		}

		.navbar-default .navbar-brand {
		    color: #fff;
		    font-weight: normal;
		    background-color: transparent;
		}

		.navbar-default .navbar-brand:focus, .navbar-default .navbar-brand:hover {
		    color: #fff;
		    font-weight: bold;
		    background-color: transparent;
		}

		.navbar-default .navbar-nav>.open>a, .navbar-default .navbar-nav>.open>a:focus, .navbar-default .navbar-nav>.open>a:hover {
		    color: #fff;
		    background-color: transparent;
		}

		.dropdown-menu>li>a:focus, .dropdown-menu>li>a:hover {
		    color: #fff;
		    text-decoration: underline;
		    font-weight: bold;
		    background-color: #1563ff;
		}

		.dropdown-menu>li>a {
		    color: #fff;
		    text-decoration: none;
		    font-weight: normal;
		    background-color: #1563ff;
		}	


	.dropdown-menu {
	    background-color: #1563ff;
	}

	.navbar-default .navbar-nav>.active>a, .navbar-default .navbar-nav>.active>a:focus, .navbar-default .navbar-nav>.active>a:hover {
	    color: #fff;
	    background-color: #0051f3;;
	}		

	a {
		color: #1563ff;
	}

	.label-info[href]:focus, .label-info[href]:hover {
	    background-color: #1563ff;
	}


	.alert-info {
	    color: #1563ff;
	    background-color: #fff;
	    border-color: #0051f3;
	    margin-right: 30px;
	    margin-left: 30px;
	}
	</style>
	<nav class="navbar navbar-default navbar-fixed-top" id="CFP2-DCO" style="background-color: #1563ff;">
	<div class="container-fluid">
		<!-- Brand and toggle get grouped for better mobile display -->
		<div class="navbar-header">
		<button type="button" class="navbar-toggle collapsed" data-toggle="collapse" data-target="#bs-example-navbar-collapse-1" aria-expanded="false">
			<span class="sr-only">Toggle navigation</span>
			<span class="icon-bar"></span>
			<span class="icon-bar"></span>
			<span class="icon-bar"></span>
		</button>
		<a class="navbar-brand" href="#">A-CFP2-DCO-Chameleon</a>
		</div>
		
		<div class="collapse navbar-collapse" id="bs-example-navbar-collapse-1">
		<ul class="nav navbar-nav navbar-right">
			
			<!-- <li class="dashboard"><a href="dashboard.php">Dashboard</a></li> -->

			<li class="dashboard1"><a href="dashboard1.php">Dashboard</a></li>

			<li class="host"><a href="host.php">HOST</a></li>
			
			<!--<li class="dlfiles"><a href="dlfiles.php">Download</a></li>-->	
			<!--
			
			-->
			<li class="ddm"><a href="ddm.php">DDM</a></li>
			<li class="laser"><a href="laser.php">Laser</a></li>
								
			<li class="prbs1"><a href="prbs1.php">PRBS</a></li>
			<li class="dlfiles"><a href="dlfiles.php">Download</a></li>
			
			<!-- <li class="dsp"><a href="dsp.php">DSP</a></li> -->

<!-- 			<a href="#" class="dropdown-toggle" data-toggle="dropdown" role="button" aria-haspopup="true" aria-expanded="false">MDIO Registers <span class="caret"></span></a>
				<ul class="dropdown-menu">
					<li class="reg_map"><a href="reg_map.php">Register Map</a></li>
					<li class="reg_rw"><a href="reg_rw.php">Register Read/Write</a></li>			
				</ul>
			</li>
 -->
<!-- 			<li class="dlfiles"><a href="dlfiles.php">Download</a></li>
 -->
			<!-- <li class="upgrade hide"><a href="upgrade.php">FW Upgrade</a></li> -->

			<li class="dropdown <?= $Debug?>">
			<a href="#" class="dropdown-toggle" data-toggle="dropdown" role="button" aria-haspopup="true" aria-expanded="false">NEO Debug <span class="caret"></span></a>
				<ul class="dropdown-menu">
				<li class="adc"><a href="adc.php">ADC</a></li>
				<li class="dac"><a href="dac.php">DAC</a></li>
				<li class="abc"><a href="abc.php">ABC</a></li>
				<li class="cdm"><a href="cdm.php">CDM</a></li>
				<li class="dsp"><a href="dsp.php">DSP</a></li>
				<li class="gpio"><a href="gpio.php">GPIO - module</a></li>
				<li class="itla"><a href="itla.php">ITLA</a></li>
				<li class="trace"><a href="trace.php">Trace</a></li>
				<li class="pcba_test"><a href="pcba_test.php">PCBA Test</a></li>
				<li class="dlfiles"><a href="dlfiles.php">NEO Download</a></li>		
				<li class="package"><a href="package.php">Package</a></li>	
				<li role="separator" class="divider"></li>
				<li class="gpio2  <?= $Debug?>"><a href="gpio2.php">GPIO</a></li>
				<li class="mod_vr1a"><a href="mod_vr1a.php">Alarm Registers</a></li>	
				<li class="constellation <?= $Debug?>"><a href="constellation.php">Constellation</a></li>
				<li class="reg_map"><a href="reg_map.php">Register Map</a></li>
				<li class="reg_rw"><a href="reg_rw.php">Register Read/Write</a></li>	


				<li role="separator" class="divider"></li>
				<li class="settings"><a href="settings.php">Settings</a></li>
				<li class="debug <?=$Debug?>"><a href="debug.php">Debug</a></li>
				<li class="flash <?=$Debug?>"><a href="flash.php">Flash View</a></li>
				<li class="eventlog <?=$Debug?>"><a href="eventlog.php">Event Log</a></li>
				</ul>
			</li>
			

			<li class="dropdown hide">
			<a href="#" class="dropdown-toggle" data-toggle="dropdown" role="button" aria-haspopup="true" aria-expanded="false">System <span class="caret"></span></a>
			<ul class="dropdown-menu">
				<li class="settings"><a href="settings.php">Settings</a></li>
				<li class="debug <?=$Debug?>"><a href="debug.php">Debug</a></li>
				<li class="flash <?=$Debug?>"><a href="flash.php">Flash View</a></li>
				
				<li><a href="#" data-toggle="modal" data-target="#myAbout">About...</a></li>
			</ul>
			</li>
			<!--
			<li class="dropdown">
			<a href="#" class="dropdown-toggle" data-toggle="dropdown" role="button" aria-haspopup="true" aria-expanded="false">Register <span class="caret"></span></a>
			<ul class="dropdown-menu">
				<li class="reg_map"><a href="reg_map.php">Register Map</a></li>
				<li class="mod_vr"><a href="mod_vr.php">Module VR 1</a></li>
				<li class="mod_vr1"><a href="mod_vr1.php">Module VR 1 new</a></li> 
				<li class="reg_rw"><a href="reg_rw.php">Register Read/Write</a></li>
				<li class="ddm"><a href="lane_vr.php">LANEs VR</a></li> 
			</ul>
			
			</li>
			
			<li class="debug"><a href="debug.php">Debug</a></li>
			<li id="settings"><a href="settings.php">Settings</a></li> 

			<li class="dropdown">
			<a href="#" class="dropdown-toggle" data-toggle="dropdown" role="button" aria-haspopup="true" aria-expanded="false">System <span class="caret"></span></a>
			<ul class="dropdown-menu">
				<li class="settings"><a href="settings.php">Settings</a></li>
				<li class="debug"><a href="debug.php">Debug</a></li>
				<li role="separator" class="divider"></li>
				<li><a href="#" data-toggle="modal" data-target="#myAbout">About...</a></li>
			</ul>
			</li>
			-->
		</ul>
		
		</div>
	</div>
	</nav>
	<br><br><br><br>
	<div class="modal fade" id="myAbout" tabindex="-1" role="dialog" aria-labelledby="myModalLabel">
	  <div class="modal-dialog modal-sm" role="document">
	    <div class="modal-content">
	      <div class="modal-header">
	        <button type="button" class="close" data-dismiss="modal" aria-label="Close"><span aria-hidden="true">&times;</span></button>
	        <h4 class="modal-title" id="myModalLabel">About</h4>
	      </div>
	      <div class="modal-body">
	      	<center>
        		<img alt="Brand" src="./assets/imgs/logo-neophotonics02.png"> 
				<h3>Webview</h3>
				<br>
				<p>A-CFP2-DCO-Chameleon</p>
				<br>
				<span class="<?= ($Debug=="hide")?"show":"hide" ?>" style="color:#cccccc">Demo at NSV</span>
				</center>
	      </div>
	    </div>
	  </div>
	</div>
		

<script src="./assets/holder.min.js"></script>
<script src="./assets/jquery.min.js"></script>
	<script type="text/javascript">

		$(document).ready(function(){
			$("#CFP-DCO").hide();
			$("#CFP2-DCO").hide();

			var aid = (window.location.pathname.split("/")[1]).split(".")[0];
			//console.log(aid);
			$("."+aid).attr('class', 'active');


			var prod_name = localStorage.getItem('prod_name');
			//alert(prod_name);

			if(prod_name)
			{
				$("#"+prod_name).show();
			}
			else
			{
				$("#CFP2-DCO").show();
			}

		});

	</script>