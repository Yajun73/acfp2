<html>
<head>
	<meta charset="utf-8">
	<link href="./assets/bootstrap.min.css" rel="stylesheet">
	<link rel="stylesheet" href="./assets/font-awesome.min.css">
	<link href="./assets/webview.css" rel="stylesheet">
	<link href="./assets/toastr.min.css" rel="stylesheet">



	<title>Webview-Register Map</title>
<style>
	.reg_field{
		font-size:30px;
		line-height:30px;
		width:100px;
		border:1px
		solid #eee;
	}

	.prefix{
		font-size:30px;
		line-height:30px;
		color:#ccc;
	}

	.txt{
		width:40px;
		height:40px;
		border:1px
		solid #ccc;
		font-size:19px;
		font-weight:bolder;
		padding-left:13px;
		background:#eee;
	}

	.idx{
		width:20px;
		height:18px;
		border:10px;
		font-size:7px;
		padding-left:18px;
		padding-top:0px;
		color:#ccc;
	}

</style>
</head>

<?php
	$j = 0;
	$table_36 = [
		['8000','807F','RO',' 128',' 8',' CFP NVR 1. Basic ID Registers'],
		['8080','80FF','RO',' 128',' 8',' CFP NVR 2. Extended ID Registers; MSA-100GLH Module Alarm/Warning Threshold Registers'],
		// ['8080','80C6','RO',' 128',' 8',' CFP NVR 2. Extended ID Registers'],
		// ['80C8','80FF','RO',' 128',' 8',' CFP NVR 2. MSA-100GLH Module Alarm/Warning Threshold Registers'],

		['8100','817F','RO',' 128',' 8',' CFP NVR 3. Network Lane BOL Measurement Registers'],
		['8180','81FF','RO',' 128',' 8',' CFP NVR 4. MSA-100GLH Extended ID Registers'],
		['8200','83FF','RO',' 4x128',' N/A',' MSA Reserved'],
		['8400','847F','RO',' 128',' 8',' Vendor NVR 1. Vendor Data Registers'],
		['8480','84FF','RO',' 128',' 8',' Vendor NVR 2. Vendor Data Registers'],
		['8500','86FF','RO',' 4x128',' 8',' ACO NVR registers [V2.6].'],
		['8700','87FF','RO',' 2x128',' 8',' MSA Reserved'],
		['8800','887F','RW',' 128',' 8',' User NVR 1. User Data Registers'],
		['8880','88FF','RW',' 128',' 8',' User NVR 2. User Data Registers'],
		['8900','8EFF','RO',' 12x128',' N/A',' MSA Reserved'],
		['8900','8EFF','RW',' 12x128',' 16',' User NVR 3. ACO specific User data registers [V2.6].'],
		['9000','9FFF','N/A',' 4096',' N/A',' Reserved for Vendor private use'],
		['B000','B07F','RW',' 128',' 16',' MSA-100GLH Module VR1: Command/Setup/Control/FAWS Registers'],
		['B080','B17F','RO',' 2x128',' N/A',' MSA Reserved'],
		['B180','B2FF','RW',' 3x128',' 16',' MSA-100GLH Module VR1: Network Lane FAWS/Status Registers'],
		['B300','B57F','RW',' 5x128',' 16',' MSA-100GLH Module VR2: Network Lane Control/Data Registers'],
		['B580','B5FF','RW',' 128',' 16',' MSA-100GLH Module VR2: Network Lane OTN/FEC-related Registers'],
		['B600','B6FF','RW',' 2x128',' 16',' MSA-100GLH Module VR1: Host Lane FAWS/Control/Status Registers'],
		['B700','B77F','RW',' 2x128',' 16',' MSA-100GLH Module VR1: Host Lane OTN/FEC-related Registers'],
		['B780','B7FF','RO',' 128',' N/A',' MSA Reserved'],
		['B800','BAFF','RW',' 6x128',' 16',' MSA-100GLH Module VR2: Network Lane Modulation Format Dependent'],
		['BB00','BBFF','RO',' 2x128',' N/A',' MSA Reserved'],
		['BC00','BFFF','RW',' 1024',' 16',' MSA-100GLH Module VR2: Bulk Data Transfer Registers']
	];
	function get_td_style ($i)
	{
		/*
		#F0F0F0	 	#FFB5B5	 	#FFD9EC	 	#CEFFCE	 	#E6CAFF
		#DDDDFF	 	#C4E1FF	 	#D9FFFF	 	#D7FFEE	 	#CEFFCE
		#E8FFC4	 	#FFFFCE	 	#FFF4C1	 	#FFE4CA	 	#FFDAC8
		#EBD6D6	 	#DEDEBE	 	#C4E1E1	 	#E6E6F2	 	#E2C2DE
		*/
	// $bgcolor = [
	// 	'#F0F0F0', 	'#FFB5B5', 	'#FFD9EC',	 '#CEFFCE',	 '#E6CAFF',
	// 	'#DDDDFF',	'#C4E1FF',	'#D9FFFF',	 '#D7FFEE',	 '#CEFFCE',
	// 	'#E8FFC4',	'#FFFFCE',	'#FFF4C1',	 '#FFE4CA',	 '#FFDAC8',
	// 	'#EBD6D6',	'#DEDEBE',	'#C4E1E1',	 '#E6E6F2',	 '#E2C2DE',
	// 	'#F0F0F0', 	'#FFB5B5', 	'#FFD9EC',	 '#CEFFCE',	 '#E6CAFF',
	// 	'#DDDDFF',	'#C4E1FF',	'#D9FFFF',	 '#D7FFEE',	 '#CEFFCE',
	// 	'#E8FFC4',	'#FFFFCE',	'#FFF4C1',	 '#FFE4CA',	 '#FFDAC8',
	// 	'#EBD6D6',	'#DEDEBE',	'#C4E1E1',	 '#E6E6F2',	 '#E2C2DE'
	// ];

	// 	}

		if( ($i >= hexdec('0x8000')) && ($i <= hexdec('0x807F')) )
			echo "#F0F0F0";

		else if( ($i >= hexdec('0x8080')) && ($i <= hexdec('0x80FF')) )
			echo "#FFB5B5";

		// else if( ($i >= hexdec('0x8080')) && ($i <= hexdec('0x80C6')) )
		// 	echo "#FFB5B5";
		// else if( ($i >= hexdec('0x80C8')) && ($i <= hexdec('0x80FF')) )
		// 	echo "#E6CAFF";

		else if( ($i >= hexdec('0x8100')) && ($i <= hexdec('0x817F')) )
			echo "#FFD9EC";
		else if( ($i >= hexdec('0x8180')) && ($i <= hexdec('0x81FF')) )
			echo "#CEFFCE";

		else if( ($i >= hexdec('0x8200')) && ($i <= hexdec('0x83FF')) )
		    echo "#DDDDFF";
		else if( ($i >= hexdec('0x8400')) && ($i <= hexdec('0x847F')) )
			echo "#C4E1FF";
		else if( ($i >= hexdec('0x8480')) && ($i <= hexdec('0x84FF')) )
			echo "#D9FFFF";
		else if( ($i >= hexdec('0x8500')) && ($i <= hexdec('0x86FF')) )
			echo "#D7FFEE";
		else if( ($i >= hexdec('0x8700')) && ($i <= hexdec('0x87FF')) )
			echo "#CEFFCE";

		else if( ($i >= hexdec('0x8800')) && ($i <= hexdec('0x887F')) )
			echo "#E8FFC4";
		else if( ($i >= hexdec('0x8880')) && ($i <= hexdec('0x88FF')) )
			echo "#FFFFCE";
		else if( ($i >= hexdec('0x8900')) && ($i <= hexdec('0x8EFF')) )
			echo "#FFF4C1";
		else if( ($i >= hexdec('0x9000')) && ($i <= hexdec('0x9FFF')) )
			echo "#FFE4CA";
		else if( ($i >= hexdec('0xB000')) && ($i <= hexdec('0xB07F')) )
			echo "#FFDAC8";

		else if( ($i >= hexdec('0xB080')) && ($i <= hexdec('0xB17F')) )
			echo "#EBD6D6";
		else if( ($i >= hexdec('0xB180')) && ($i <= hexdec('0xB2FF')) )
			echo "#DEDEBE";
		else if( ($i >= hexdec('0xB300')) && ($i <= hexdec('0xB57F')) )
			echo "#C4E1E1";
		else if( ($i >= hexdec('0xB580')) && ($i <= hexdec('0xB5FF')) )
			echo "#E6E6F2";
		else if( ($i >= hexdec('0xB600')) && ($i <= hexdec('0xB6FF')) )
			echo "#E2C2DE";

		else if( ($i >= hexdec('0xB700')) && ($i <= hexdec('0xB77F')) )
			echo "#F0F0F0";
		else if( ($i >= hexdec('0xB780')) && ($i <= hexdec('0xB7FF')) )
			echo "#FFB5B5";
		else if( ($i >= hexdec('0xB800')) && ($i <= hexdec('0xBAFF')) )
			echo "#FFD9EC";
		else if( ($i >= hexdec('0xBB00')) && ($i <= hexdec('0xBBFF')) )
			echo "#CEFFCE";
		else if( ($i >= hexdec('0xBC00')) && ($i <= hexdec('0xBFFF')) )
			echo "#E6CAFF";
		else
			echo "#666";
	}
?>
<body>

	<?php include 'menu.php' ?>

<!-- 	<div class="alert alert-info alert-dismissible" role="alert" id="info_bar">
	  <button type="button" class="close" data-dismiss="alert" aria-label="Close">
	  	<span aria-hidden="true">&times;</span>
	  </button>
	  <i class="fa fa-exclamation-triangle"></i>&nbsp;
	  <span id="info_bar_text"> connect info </span>
	</div>  -->

	<div class="row">
	
		<div class="col-md-12" style="padding-bottom: 10px;">
			<a name="top"></a>
			<div class="col-md-12">
				<table class="table table-hover">
				<?php 
					$i = 0;
					foreach ($table_36 as $row) {
					if($i%12==0) echo "<tr>";
				?>
				<td>
				<a style="cursor: hand;" id="<?= '0x'.$row[0] ?>" class="label label-info" href="#<?= $row[0] ?>" title="<?= $row[5] ?>">
					<?= $row[0] ?>~<?= $row[1] ?>
				</a>
				</td>

				<?php 
					$i++;
					if($i%12==0) echo "</tr>";
				} ?>
				
				</table>
			</div>
		</div>

		<div class="col-md-12">
			<span class="pull-right">
				<span id="loading"><img src="assets/imgs/upload.gif" width="24"></span>
				<a style="cursor: hand" onclick="checksum_all_and_tag1()">Checksum</a>
				&nbsp;&nbsp;&nbsp;&nbsp;

				<a style="cursor: hand" data-toggle="modal" data-target="#myModal1">Data Check</a>
				&nbsp;&nbsp;&nbsp;&nbsp;
				<a style="cursor: hand" onclick="get_part()" >Update 8000~81FF</a>
				&nbsp;&nbsp;&nbsp;&nbsp;
				<a style="cursor: hand" onclick="get_all()" >Update All</a>
			</span>
			
			<table id="t_reg_map" class="table table-hover table-condensed"> 
			<!-- <table id="t_reg_map" class="table table-hover">  -->
				<tr>
					<th></th>
					<th>0x0</th>
					<th>0x1</th>
					<th>0x2</th>
					<th>0x3</th>
					<th>0x4</th>
					<th>0x5</th>
					<th>0x6</th>
					<th>0x7</th>
					<th>0x8</th>
					<th>0x9</th>
					<th>0xA</th>
					<th>0xB</th>
					<th>0xC</th>
					<th>0xD</th>
					<th>0xE</th>
					<th>0xF</th>
				</tr>
			<?php 
				$reg_start 	= 32768;
				$reg_end 	= 49151;
				for($i=$reg_start; $i<=$reg_end; $i=$i+16) 
				// for($i=$reg_start; 
				// 	($i>=$reg_start && $i<36608) || ($i>36863 && $i<40960) || ($i>45055 && $i<=$reg_end); 
				// 	$i=$i+16) 
				{
					if($i>=36608 && $i<=36863) continue; //skip register 0x8F00 ~ 0x8FFF
					if($i>=40960 && $i<=45055) continue; //skip register 0xAxxx 

					foreach ($table_36 as $row) {
						if( ($i >= hexdec('0x'.$row[0])) && ($i <= hexdec('0x'.$row[1])) )
						{
							$rw_flag = $row[2];
							break;
						}
					}
			?>	
			<tr>
				<th width="10%">
					<a name="<?= strtoupper(dechex($i)) ?>" style="cursor:hand" onclick="getRegVal('<?= $i ?>')">
					<?= '0x' . strtoupper(dechex($i)) ?> 
					</a>
					<a href="#top" title="go to top"><i class="glyphicon glyphicon-menu-up pull-right"></i></a>
				</th>

				<?php 
					for($j=0; $j<16; $j++) 
					{ 
						$reg_cell = $i + $j;
				?>
				<td id="cell_<?= $i ?>_<?= $j ?>" class="<?= '0x' . strtoupper(dechex($reg_cell)) ?>" title="<?= '0x' . strtoupper(dechex($reg_cell)) ?>" style="background: <?php get_td_style($i+$j) ?>">
					0
				</td>
				<?php } ?>
			</tr>
		<?php } ?>
			</table>

		</div>

	</div>

	<br><br>

	<!-- Modal -->
	<?php $reg_length = 15 ?>
	<div class="modal fade" id="myModal" tabindex="-1" role="dialog" aria-labelledby="myModalLabel">
	<div class="modal-dialog" role="document">
	<div class="modal-content">
	  <div class="modal-header">
	    <button type="button" class="close" data-dismiss="modal" aria-label="Close"><span aria-hidden="true">&times;</span></button>
	    <h4 class="modal-title" id="myModalLabel">Register Info</h4>
	  </div>
	  <div class="modal-body">

		<span class="prefix">0X</span>
		<input id="modal_info" type="text" class='reg_field' readonly>

		<span style="font-size: 32; color: blue" id="reg_ascii"></span>
		<br><br>
		<table id='rt'>
		<tr>
			<?php for($i=$reg_length; $i>=0 ; $i--) {?>
			<td id='rt_<?= $i ?>' class="txt">1</td>
			<?php } ?>
		</tr>

		<tr>
			<?php for($i=$reg_length; $i>=0 ; $i--) {?>
			<td class="idx"><?= $i ?></td>
			<?php } ?>
		</tr>

		</table>

	  </div>
	  <div class="modal-footer">
	    <button type="button" class="btn btn-default" data-dismiss="modal">Close</button>
	  </div>
	</div>
	</div>
	</div>



	<!-- Modal upload data file -->
	<div class="modal fade" id="myModal1" tabindex="-1" role="dialog" aria-labelledby="myModalLabel">
	<div class="modal-dialog" role="document">
	<div class="modal-content">
	  <div class="modal-header">
	    <button type="button" class="close" data-dismiss="modal" aria-label="Close"><span aria-hidden="true">&times;</span></button>
	    <h4 class="modal-title" id="myModalLabel">Upload Data File</h4>
	  </div>
	  <div class="modal-body">
	  <form>
			<table class="table table-hover table-condensed">
				<tr>
					<td>
						<input type="file" id="dlfile" name="dlfile">
					</td>
				</tr>

				<tr>
					<td>
						<button type="submit" id="btn_upload" class="btn btn-success">Submit</button>
					</td>
				</tr>

				<tr>
					<td>
						<span id="upload"><img src="assets/imgs/upload.gif" width="48"></span>
						<span id="fileinfo"></span>
					</td>
				</tr>
			</table>
		</form>

	  </div>
	  <div class="modal-footer">
	    <button type="button" class="btn btn-default" data-dismiss="modal">Close</button>
	  </div>
	</div>
	</div>
	</div>

	<script src="./assets/jquery.min.js"></script>
	<script src="./assets/bootstrap.min.js"></script>	
	<script src="./assets/toastr.min.js"></script>	

	<script type="text/javascript">
		function check_connect_status()
		{
			$("#info_bar").hide();
			url = "cgi/cgi_host.php?opt=check_connect_status";
			$.get(url, function(data, status){
				//console.log(data);
				if(data == 'connect_error')
				{
					$("#info_bar_text").html("Please check COM port connectivity ...");
					$("#info_bar").show();
				}

			});
		}

		function sleep (time) {
			return new Promise((resolve) => setTimeout(resolve, time));
		}

		toastr.options = {
			  "closeButton": false,
			  "debug": false,
			  "newestOnTop": false,
			  "progressBar": false,
			  "positionClass": "toast-top-center",
			  "preventDuplicates": false,
			  "onclick": null,
			  "showDuration": "300",
			  "hideDuration": "1000",
			  "timeOut": "5000",
			  "extendedTimeOut": "1000",
			  "showEasing": "swing",
			  "hideEasing": "linear",
			  "showMethod": "fadeIn",
			  "hideMethod": "fadeOut"
			};

 		function bind_regval(reg_val)
 		{
 			$("#modal_info").val((reg_val.toString(16)).toUpperCase());

 			// alert(String.fromCharCode(reg_val));
 			if (reg_val>32 && reg_val<127)
 			{
 				$("#reg_ascii").html(String.fromCharCode(reg_val));
 			}

			url = "cgi/cgi_reg.php?opt=get_regval&reg_val=" + '0x' + reg_val.toString(16);
			$.get(url, function(data, status){
				//console.log(data);
				for(i=0; i<data.length; i++)
				{
					$("#rt_" + i).html(data[i]);
				}

			});

 		}

		function getRegVal(reg)
		{
			//alert("get: " + reg);
			url = "cgi/cgi_reg.php?opt=get_regmap&reg=" + reg;
			$.get(url, function(data, status){
				//d = JSON.parse(data);
				//console.log(data);
				d = data.split(',');
				//console.log(d);
				for(i=0; i<16; i++)
				{
					reg_val = "0x" + (parseInt(d[i]).toString(16)).toUpperCase();
					cell_info = "<span onclick=\"bind_regval(" + reg_val + ")\" data-toggle=\"modal\" data-target=\"#myModal\"> " + reg_val + "</span>";

		 			if (reg_val>32 && reg_val<127)
		 			{
		 				// $("#reg_ascii").html(String.fromCharCode(reg_val));
		 				reg_ascii_str = "<br>" + "<span style='font-weight:bolder;color:#0000ff'>" + String.fromCharCode(reg_val) + "</span>";
		 			}
		 			else
		 			{
		 				reg_ascii_str = '';
		 			}

					$("#cell_" + reg + "_" + i).html(cell_info + reg_ascii_str);
				}
			
			});
		}

		function get_all()
		{
			$("#loading").show();
			sleep(3000).then(() => {
			   toastr["warning"]("updating, it takes about 3 minutes...");
			})
			
			for(reg=32768; reg<=49151; reg=reg+16 )
			{
				for(i=0; i<16; i++)
				{
					$("#cell_" + reg + "_" + i).html(0);
				}
			}

			for(reg=32768; reg<=49151; reg=reg+16 )
			{
				getRegVal(reg);
			}

			sleep(2.3*60*1000).then(() => {
			   toastr["success"]("update completed!");
			})
			$("#loading").hide();						
		}

		function get_part()/*8000~81FF*/
		{
			toastr["warning"]("updating, please wait ...");

			$("#0x8000").removeClass().addClass("label label-info");
			$("#0x8080").removeClass().addClass("label label-info");
			$("#0x8100").removeClass().addClass("label label-info");
			$("#0x8180").removeClass().addClass("label label-info");

			for(reg=32768; reg<=33279; reg=reg+16 )
			{
				for(i=0; i<16; i++)
				{
					$("#cell_" + reg + "_" + i).html(0);
				}
			}

			for(reg=32768; reg<=33279; reg=reg+16 )
			{
				getRegVal(reg);
			}

			sleep(5000).then(() => {
			   toastr["success"]("update completed!");
			})
			
		}


		function checksum_all_and_tag1()
		{
			$("#loading").show();
			toastr["success"]("checksum completed!");
			var p1 = '0x8000,0x807E,0x807F'.split(",");
			var p2 = '0x8080,0x80FE,0x80FF'.split(",");
			var p3 = '0x8100,0x817F,0x8180'.split(",");
			var p4 = '0x8180,0x81FE,0x81FF'.split(",");
			//p1------------------------------------------------------------------------
			p1_sum = 0
			for(i=parseInt(p1[0]); i<=parseInt(p1[1]); i++)
			{
				selector = '0x' + parseInt(i).toString(16).toUpperCase();
				p1_sum += parseInt($("." + selector).text());
			}
			p1_checksum = parseInt($("." + p1[2]).text());

			// compare ...
			console.log("--->p1 checksum result: " + (p1_sum & 0xFF) + ", " + p1_checksum);
			if( (p1_sum & 0xFF) == p1_checksum)
			{
				$("#"+p1[0]).removeClass();
				$("#"+p1[0]).addClass("label label-success");
			}
			else
			{
				$("#"+p1[0]).removeClass();
				$("#"+p1[0]).addClass("label label-danger");
			}
			//p2------------------------------------------------------------------------
			p2_sum = 0
			for(i=parseInt(p2[0]); i<=parseInt(p2[1]); i++)
			{
				selector = '0x' + parseInt(i).toString(16).toUpperCase();
				p2_sum += parseInt($("." + selector).text());
			}
			p2_checksum = parseInt($("." + p2[2]).text());

			// compare ...
			console.log("--->p2 checksum result: " + (p2_sum & 0xFF) + ", " + p2_checksum);
			if( (p2_sum & 0xFF) == p2_checksum)
			{
				$("#"+p2[0]).removeClass();
				$("#"+p2[0]).addClass("label label-success");
			}
			else
			{
				$("#"+p2[0]).removeClass();
				$("#"+p2[0]).addClass("label label-danger");	
			}

			//p3------------------------------------------------------------------------
			p3_sum = 0
			for(i=parseInt(p3[0]); i<=parseInt(p3[1]); i++)
			{
				selector = '0x' + parseInt(i).toString(16).toUpperCase();
				p3_sum += parseInt($("." + selector).text());
			}
			p3_checksum = parseInt($("." + p3[2]).text());

			// compare ...
			console.log("--->p3 checksum result: " + (p3_sum & 0xFF) + ", " + p3_checksum);
			if( (p3_sum & 0xFF) == p3_checksum)
			{
				$("#"+p3[0]).removeClass();
				$("#"+p3[0]).addClass("label label-success");
			}
			else
			{
				$("#"+p3[0]).removeClass();
				$("#"+p3[0]).addClass("label label-danger");	
			}

			//p4------------------------------------------------------------------------
			p4_sum = 0
			for(i=parseInt(p4[0]); i<=parseInt(p4[1]); i++)
			{
				selector = '0x' + parseInt(i).toString(16).toUpperCase();
				p4_sum += parseInt($("." + selector).text());
			}
			p4_checksum = parseInt($("." + p4[2]).text());

			// compare ...
			console.log("--->p4 checksum result: " + (p4_sum & 0xFF) + ", " + p4_checksum);
			if( (p4_sum & 0xFF) == p4_checksum)
			{
				$("#"+p4[0]).removeClass();
				$("#"+p4[0]).addClass("label label-success");
			}
			else
			{
				$("#"+p4[0]).removeClass();
				$("#"+p4[0]).addClass("label label-danger");
			}


			$("#loading").hide();
		}

		$(document).ready(function(){
			$("#upload").hide();
			$("#loading").hide();
			check_connect_status();
			$("#info_bar").hide();

			//form Submit
			$("form").submit(function(evt){	
					if($("#dlfile").val() == "")
					{
						//alert("Please select a file first!");
						$("#fileinfo").html("<font color=red>Please select a file first !</font>");
						return false;
					}

					$("#upload").show();
					$("#fileinfo").html("&nbsp;&nbsp;<font color=green>Please wait ...</font>");
					//evt.preventDefault();
					var formData = new FormData($(this)[0]);
					$.ajax({
						url: 'cgi/cgi_reg.php?opt=set_dlfiles',
						type: 'POST',
						data: formData,
						async: true,
						cache: false,
						contentType: false,
						enctype: 'multipart/form-data',
						processData: false,
						success: function (response) {
							//fileinfo = response.split(",")
							// alert(fileinfo[0] + ": " + fileinfo[1]);
							$("#upload").hide();
							//$("#fileinfo").html("File size: " + fileinfo[1] + " Type: " + fileinfo[2]);
							//$("#fileinfo").html(response);
							// console.log(response);

							d = JSON.parse(response)
							//console.log(d)
							$.each(d,function(index,value){
								
								cell_val = parseInt($(".0x" + index).text());
								console.log(index + "--->" + value + "--->" + cell_val);

								if(parseInt(cell_val) != parseInt(value))
								{
									$(".0x" + index).attr("style", $(".0x" + index).attr("style") + ";color:#FF0000");
								}
								else
								{
									console.log("data check!" + cell_val);
								}

								$("#myModal1").modal('hide');  
							});
							

						}
					});
					return false;
				});


			//toastr.info('Are you the 6 fingered man?');
			// toastr.options = {
			//   "closeButton": false,
			//   "debug": false,
			//   "newestOnTop": false,
			//   "progressBar": false,
			//   "positionClass": "toast-top-center",
			//   "preventDuplicates": false,
			//   "onclick": null,
			//   "showDuration": "300",
			//   "hideDuration": "1000",
			//   "timeOut": "2000",
			//   "extendedTimeOut": "1000",
			//   "showEasing": "swing",
			//   "hideEasing": "linear",
			//   "showMethod": "fadeIn",
			//   "hideMethod": "fadeOut"
			// };
			// toastr["success"]("update completed!", "info");
			
		});
	</script>

</body>
</html>